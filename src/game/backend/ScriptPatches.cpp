#include "ScriptPatches.hpp"

#include "game/backend/ScriptPointers.hpp"
#include "game/pointers/Pointers.hpp"

#include "types/script/scrProgram.hpp"

namespace YimMenu
{
	std::optional<uint32_t> ScriptPatches::Patch::GetPC()
	{
		if (m_Pc.has_value())
			return m_Pc;

		auto data = GetInstance().GetDataImpl(m_Hash);

		if (!data)
			return std::nullopt;

		// Resolve against this program's original copy. A disk cache can refer to
		// another script revision even when its address is inside the code bounds.
		m_Pc = m_Pointer.Resolve(data);

		return m_Pc;
	}

	void ScriptPatches::Patch::Apply()
	{
		auto pc = GetPC();
		auto data = GetInstance().GetDataImpl(m_Hash);

		if (!pc || !data || m_PatchedBytes.empty() || *pc > data->GetSize() || m_PatchedBytes.size() > data->GetSize() - *pc)
			return;

		if (m_OriginalBytes.size() == 0)
		{
			m_OriginalBytes.resize(m_PatchedBytes.size());
			if (!data->Read(*pc, m_OriginalBytes)) { m_OriginalBytes.clear(); return; }
		}

		data->Write(*pc, m_PatchedBytes);
	}

	void ScriptPatches::Patch::Restore()
	{
		if (m_OriginalBytes.size() == 0)
			return; // nothing to restore

		auto pc = GetPC();
		auto data = GetInstance().GetDataImpl(m_Hash);

		if (!pc || !data)
			return;

		data->Write(*pc, m_OriginalBytes);
	}

	ScriptPatches::Patch::Patch(joaat_t script, ScriptPointer pointer, std::vector<uint8_t> patch) :
	    m_PatchedBytes(patch),
	    m_Pointer(pointer),
	    m_Enabled(false),
	    m_Pc(std::nullopt),
	    m_OriginalBytes({}),
	    m_Hash(script)
	{
	}

	void ScriptPatches::Patch::Enable()
	{
		if (!m_Enabled)
		{
			Apply();
			m_Enabled = true;
		}
	}

	void ScriptPatches::Patch::Disable()
	{
		if (m_Enabled)
		{
			Restore();
			m_Enabled = false;
		}
	}

	void ScriptPatches::Patch::Update()
	{
		if (m_Enabled)
		{
			Apply();
		}
		else
		{
			Restore();
		}
	}

	void ScriptPatches::Patch::ResetForProgram()
	{
		m_Pc.reset();
		m_OriginalBytes.clear();
	}

	bool ScriptPatches::Patch::InScope(std::uint32_t hash)
	{
		return m_Hash == hash;
	}

	std::shared_ptr<ScriptPatches::Patch> ScriptPatches::AddPatchImpl(joaat_t script, ScriptPointer pointer, std::vector<uint8_t> patch)
	{
		auto scr_patch = std::make_shared<Patch>(script, pointer, patch);

		// add patch to map
		m_Patches.push_back(scr_patch);

		// find existing programs to register
		if (!Pointers.ScriptPrograms) return scr_patch;
		for (int i = 0; i < 176; i++)
		{
			if (Pointers.ScriptPrograms[i] && Pointers.ScriptPrograms[i]->m_NameHash == script && Pointers.ScriptPrograms[i]->m_CodeSize && Pointers.ScriptPrograms[i]->m_CodeBlocks)
				RegisterProgram(Pointers.ScriptPrograms[i]);
		}

		return scr_patch;
	}

	void ScriptPatches::RemovePatchImpl(const std::shared_ptr<Patch>& patch)
	{
		if (!patch)
			return;
			
		patch->Disable();
		std::erase(m_Patches, patch);
	}

	void ScriptPatches::RegisterProgramImpl(rage::scrProgram* program)
	{
		if (!program || !program->m_CodeBlocks || !program->m_CodeSize) return;
		for (const auto& frame : m_VMFrames)
			if (frame.program != program && frame.program->m_NameHash == program->m_NameHash) return;
		// During nested VM calls this program can already expose our shadow.
		if (const auto data = GetDataImpl(program->m_NameHash); data && program->m_CodeBlocks == data->GetData()) return;
		const ProgramIdentity identity{program, program->m_CodeBlocks, program->m_CodeBlocks[0], program->m_CodeSize, program->m_Hash};
		if (const auto it = m_Programs.find(program->m_NameHash); it != m_Programs.end() && it->second == identity) return;

		// check if this program is in scope

		bool in_scope = false;

		for (auto& patch : m_Patches)
		{
			if (patch->InScope(program->m_NameHash))
			{
				in_scope = true;
				break;
			}
		}

		if (!in_scope)
			return; // avoid polluting memory with unused program bytecode

		std::unique_ptr<ScriptData> replacement;
		try { replacement = std::make_unique<ScriptData>(program); }
		catch (const std::exception& error)
		{
			LOG(WARNING) << "Script patch data unavailable: " << error.what();
			return;
		}
		for (auto& patch : m_Patches)
			if (patch->InScope(program->m_NameHash)) patch->ResetForProgram();
		m_Datas.insert_or_assign(program->m_NameHash, std::move(replacement));
		m_Programs.insert_or_assign(program->m_NameHash, identity);

		// refresh patches so they can enable themselves
		for (auto& patch : m_Patches)
		{
			if (patch->InScope(program->m_NameHash))
			{
				patch->Update();
			}
		}
	}

	void ScriptPatches::UnregisterProgramImpl(rage::scrProgram* program)
	{
		if (!program) return;
		const auto it = m_Programs.find(program->m_NameHash);
		if (it == m_Programs.end() || it->second.program != program) return;
		// Never free pages still used by a VM frame. A later registration will
		// replace the data after the active call has returned.
		for (const auto& frame : m_VMFrames) if (frame.program == program) return;
		for (auto& patch : m_Patches)
			if (patch->InScope(program->m_NameHash)) patch->ResetForProgram();
		m_Programs.erase(it);
		m_Datas.erase(program->m_NameHash);
	}

	void ScriptPatches::OnScriptVMEnterImpl(rage::scrProgram* program)
	{
		if (!program) return;
		RegisterProgramImpl(program);

		auto data = GetDataImpl(program->m_NameHash);
		const auto registered = m_Programs.find(program->m_NameHash);
		if (registered == m_Programs.end() || registered->second.program != program || registered->second.size != program->m_CodeSize
		    || registered->second.hash != program->m_Hash
		    || ((!data || data->GetData() != program->m_CodeBlocks)
		        && (registered->second.blocks != program->m_CodeBlocks || !program->m_CodeBlocks || registered->second.firstPage != program->m_CodeBlocks[0]))) data = nullptr;

		// Include untouched programs so nested leave cannot restore another
		// program's bytecode into the wrong object.
		m_VMFrames.push_back({program, program->m_CodeBlocks});
		if (data) program->m_CodeBlocks = data->GetData();
	}

	void ScriptPatches::OnScriptVMLeaveImpl(rage::scrProgram* program)
	{
		if (!m_VMFrames.empty() && m_VMFrames.back().program == program)
		{
			program->m_CodeBlocks = m_VMFrames.back().original;
			m_VMFrames.pop_back();
		}
	}

	ScriptData* ScriptPatches::GetDataImpl(joaat_t script)
	{
		if (auto it = m_Datas.find(script); it != m_Datas.end())
			return it->second.get();

		return nullptr;
	}

	ScriptPatches::ScriptPatches() = default;

	ScriptPatches::~ScriptPatches()
	{
		m_Patches.clear();
		m_Datas.clear();
	}
}
