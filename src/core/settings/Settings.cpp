#include "Settings.hpp"

#include "IStateSerializer.hpp"
#include "JsonArchive.hpp"
#include "Settings.hpp"


namespace YimMenu
{
	Settings::Settings() :
	    m_SettingsFile(),
	    m_StateSerializers(),
	    m_InitialLoadDone(false)
	{
	}

	void Settings::InitializeImpl(File settingsFile)
	{
		m_SettingsFile = settingsFile;
		auto restore = m_SettingsFile; restore += L".restore";
		if (std::filesystem::exists(restore))
		{
			try { JsonArchive::Write(m_SettingsFile, JsonArchive::Read(restore)); std::filesystem::remove(restore); }
			catch (const std::exception& e) { LOG(WARNING) << "Restauração: " << e.what(); }
		}

		if (!settingsFile.Exists())
		{
			Reset();
			return;
		}


		try
		{
			m_Json = JsonArchive::Read(m_SettingsFile);
		}
		catch (std::exception&)
		{
			LOG(WARNING) << "Detected corrupt settings, resetting settings...";
			Reset();
			return;
		}

		for (auto& serializer : m_StateSerializers)
			LoadComponentImpl(serializer);

		LOG(VERBOSE) << "All settings loaded";
		m_InitialLoadDone = true;
	}

	void Settings::TickImpl()
	{
		std::lock_guard lock(m_Mutex);
		while (!m_LateLoaders.empty())
		{
			if (auto component = std::move(m_LateLoaders.front()))
			{
				LoadComponent(component);
			}

			m_LateLoaders.pop();
		}

		if (m_InitialLoadDone && ShouldSave() && std::chrono::steady_clock::now() >= m_NextSaveRetry)
		{
			for (auto& serializer : m_StateSerializers)
				if (serializer->IsStateDirty())
					SaveComponentImpl(serializer);

			try
			{
				JsonArchive::WriteWithBackup(m_SettingsFile, m_Json);
				m_SaveRetryDelay = std::chrono::seconds(1);
				m_NextSaveRetry = {};
			}
			catch (const std::exception& e)
			{
				for (auto* serializer : m_StateSerializers) serializer->MarkStateDirty();
				m_NextSaveRetry = std::chrono::steady_clock::now() + m_SaveRetryDelay;
				m_SaveRetryDelay = std::min(m_SaveRetryDelay * 2, std::chrono::seconds(30));
				LOG(WARNING) << "Configurações não gravadas: " << e.what();
			}
		}
	}

	void Settings::AddComponentImpl(IStateSerializer* serializer)
	{
		std::lock_guard lock(m_Mutex);
		m_StateSerializers.push_back(serializer);
		if (m_InitialLoadDone)
			m_LateLoaders.push(serializer);
	}

	void Settings::LoadComponentImpl(IStateSerializer* serializer)
	{
		if (!m_Json.contains(serializer->GetSerializerComponentName()) || !m_Json[serializer->GetSerializerComponentName()].is_object())
			m_Json[serializer->GetSerializerComponentName()] = nlohmann::json::object();

		try
		{
			serializer->LoadState(m_Json[serializer->GetSerializerComponentName()]);
		}
		catch (const std::exception& e)
		{
			LOGF(FATAL, "Failed to load component {}: {}", serializer->GetSerializerComponentName(), e.what());
		}
	}

	void Settings::SaveComponentImpl(IStateSerializer* serializer)
	{
		try
		{
			serializer->SaveState(m_Json[serializer->GetSerializerComponentName()]);
		}
		catch (const std::exception& e)
		{
			LOGF(FATAL, "Failed to save component {}: {}", serializer->GetSerializerComponentName(), e.what());
		}
	}

	void Settings::Reset()
	{
		try { JsonArchive::Write(m_SettingsFile, nlohmann::json::object()); }
		catch (const std::exception& e) { LOG(WARNING) << "Configurações: " << e.what(); }
		m_Json.clear();
		m_InitialLoadDone = true;
	}

	void Settings::RequestBackupRestore()
	{
		auto& instance = GetInstance();
		std::lock_guard lock(instance.m_Mutex);
		auto backup = instance.m_SettingsFile; backup += L".bak";
		auto restore = instance.m_SettingsFile; restore += L".restore";
		JsonArchive::Write(restore, JsonArchive::Read(backup));
	}

	bool Settings::ShouldSave()
	{
		for (auto& serializer : m_StateSerializers)
			if (serializer->IsStateDirty())
				return true;

		return false;
	}
}
