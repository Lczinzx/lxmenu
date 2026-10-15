#include "Outfit.hpp"
#include "OutfitValidation.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/Natives.hpp"
#include "core/frontend/Notifications.hpp"
#include <fstream>
#include <mutex>
#include "core/util/Strings.hpp"

namespace YimMenu
{
	namespace Outfit
	{
        namespace
        {
            struct Snapshot { int handle; std::uint32_t model; OutfitComponents components; OutfitProps props; };
            std::vector<Snapshot> undo;
            std::mutex undoMutex;
        }
        bool OutfitEditor::HasUndoFor(int handle, std::uint32_t model)
        {
            std::lock_guard lock(undoMutex);
            if (undo.empty()) return false;
            if (!handle || undo.back().handle != handle || undo.back().model != model) { undo.clear(); return false; }
            return true;
        }
        bool OutfitEditor::CaptureUndoPoint()
        {
            auto ped = Self::GetPed();
            if (!ped) return false;
            Snapshot snapshot{ped.GetHandle(), ped.GetModel()};
            snapshot.components.items[0] = {};
            for (auto& [id, item] : snapshot.components.items)
            {
                item.drawable_id = PED::GET_PED_DRAWABLE_VARIATION(snapshot.handle, id);
                item.texture_id = PED::GET_PED_TEXTURE_VARIATION(snapshot.handle, id);
                item.palette_var = PED::GET_PED_PALETTE_VARIATION(snapshot.handle, id);
            }
            for (auto& [id, item] : snapshot.props.items)
            {
                item.drawable_id = PED::GET_PED_PROP_INDEX(snapshot.handle, id, 0);
                item.texture_id = PED::GET_PED_PROP_TEXTURE_INDEX(snapshot.handle, id);
            }
            std::lock_guard lock(undoMutex);
            if (!undo.empty() && (undo.back().handle != snapshot.handle || undo.back().model != snapshot.model)) undo.clear();
            if (undo.size() == 20) undo.erase(undo.begin());
            undo.push_back(std::move(snapshot));
            return true;
        }
        bool OutfitEditor::UndoLastChange()
        {
            auto ped = Self::GetPed();
            std::lock_guard lock(undoMutex);
            if (undo.empty()) return false;
            const auto& snapshot = undo.back();
            if (!ped || snapshot.handle != ped.GetHandle() || snapshot.model != ped.GetModel()) { undo.clear(); return false; }
            if (!SetSelfOutfit(snapshot.components, snapshot.props, true, false)) return false;
            undo.pop_back();
            return true;
        }

		void OutfitEditor::CheckBoundsDrawable(ComponentData& item, const int lower)
		{
			item.drawable_id = std::clamp(item.drawable_id, lower, std::max(lower, item.drawable_id_max));
		}

		void OutfitEditor::CheckBoundsTexture(ComponentData& item, const int lower)
		{
			item.texture_id = std::clamp(item.texture_id, lower, std::max(lower, item.texture_id_max));
		}

		bool OutfitEditor::SetSelfOutfit(OutfitComponents components, OutfitProps props, bool applyHair, bool recordUndo)
		{
			auto ped = Self::GetPed();
			if (!ped) return false;
			const auto handle = ped.GetHandle();
			// Validate every change before applying any part of the outfit.
			for (const auto& [id, item] : components.items)
			{
				if (!applyHair && id == 2) continue;
				if (id < 0 || id > 11 || item.drawable_id < 0 || item.texture_id < 0
				    || item.drawable_id >= PED::GET_NUMBER_OF_PED_DRAWABLE_VARIATIONS(handle, id)
				    || item.texture_id >= PED::GET_NUMBER_OF_PED_TEXTURE_VARIATIONS(handle, id, item.drawable_id)
				    || item.palette_var < -1 || item.palette_var > 3) return false;
			}
			for (const auto& [id, item] : props.items)
			{
				if (!(id == 0 || id == 1 || id == 2 || id == 6 || id == 7) || item.drawable_id < -1) return false;
				if (item.drawable_id == -1) continue;
				if (item.texture_id < 0 || item.drawable_id >= PED::GET_NUMBER_OF_PED_PROP_DRAWABLE_VARIATIONS(handle, id)
				    || item.texture_id >= PED::GET_NUMBER_OF_PED_PROP_TEXTURE_VARIATIONS(handle, id, item.drawable_id)) return false;
			}
			if (recordUndo && (!components.items.empty() || !props.items.empty())) CaptureUndoPoint();
			for (auto t : components.items)
			{
				auto item = t.second;

				auto palette_var = item.palette_var;
				if (item.palette_var == -1)
					palette_var = PED::GET_PED_PALETTE_VARIATION(handle, t.first);

				if (!applyHair && t.first == 2)
					continue;

				PED::SET_PED_COMPONENT_VARIATION(handle, t.first, item.drawable_id, item.texture_id, palette_var);
			}

			for (auto& t : props.items)
			{
				auto item = t.second;
				if (item.drawable_id == -1) PED::CLEAR_PED_PROP(handle, t.first, 1);
				else PED::SET_PED_PROP_INDEX(handle, t.first, item.drawable_id, item.texture_id, TRUE, 0);
			}
			return true;
		}

		Folder OutfitEditor::CheckFolder(std::string folderName)
		{
			if (!ValidOutfitName(folderName, true)) throw std::invalid_argument("Nome de pasta de traje invalido");
			return FileMgr::GetProjectFolder(std::filesystem::u8path("./saved_outfits/" + folderName));
		}

		bool OutfitEditor::ApplyOutfitFromJson(std::string folderName, std::string fileName, bool applyHair)
		{
			try
			{
			if (!Self::GetPed() || !ValidOutfitName(fileName) || !ValidOutfitName(folderName, true))
				throw std::invalid_argument("Selecione um arquivo de traje valido e um personagem disponivel");
			const auto file = CheckFolder(folderName).GetFile(std::filesystem::u8path(fileName)).Path();

			if (!std::filesystem::exists(file))
			{
				Notifications::Show("Traje", "O arquivo n\u00e3o existe.", NotificationType::Error);
				return false;
			}

			std::ifstream file_stream(file);
			nlohmann::json j;

			try
			{
				file_stream >> j;
			}
			catch (std::exception& e)
			{
				LOG(WARNING) << e.what();
				Notifications::Show("Traje", "O arquivo de traje contém JSON inválido.", NotificationType::Error);
				return false;
			}
			file_stream.close();

			OutfitComponents components;
			OutfitProps props;

			std::uint32_t model{};
			if (!DecodeOutfit(j, model, components, props))
				throw std::invalid_argument("Estrutura de traje invalida");
			if (model != Self::GetPed().GetModel())
			{
				Notifications::Show("Traje", "Os modelos dos personagens s\u00e3o diferentes.", NotificationType::Error);
				return false;
			}
			if (!SetSelfOutfit(components, props, applyHair))
				throw std::invalid_argument("O traje possui pecas ou texturas indisponiveis para este personagem");
			return true;
			}
			catch (const std::exception& e)
			{
				LOG(WARNING) << "Traje: " << e.what();
				Notifications::Show("Traje", "Não foi possível aplicar o traje. Confira o arquivo, o modelo e os valores das peças.", NotificationType::Error);
				return false;
			}
		}

		bool OutfitEditor::SaveOutfit(std::string fileName, std::string folder)
		{
			try
			{
			if (!Self::GetPed() || !ValidOutfitName(fileName) || !ValidOutfitName(folder, true))
				throw std::invalid_argument("Nome de traje/pasta invalido ou personagem indisponivel");
			OutfitComponents components;
			OutfitProps props;

			nlohmann::json j;
			nlohmann::json j_components;
			nlohmann::json j_props;

			const auto dot = fileName.find_last_of('.');
			auto extension = dot == std::string::npos ? std::string{} : fileName.substr(dot);
			for (auto& c : extension) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
			if (extension != ".json") fileName += ".json";
			else fileName.replace(dot, std::string::npos, ".json");

			auto model = Self::GetPed().GetModel();
			auto ped = Self::GetPed().GetHandle();

			for (auto& item : components.items)
			{
				nlohmann::json tmp;
				tmp["drawable_id"] = PED::GET_PED_DRAWABLE_VARIATION(ped, item.first);
				tmp["texture_id"] = PED::GET_PED_TEXTURE_VARIATION(ped, item.first);
				tmp["palette_var"] = PED::GET_PED_PALETTE_VARIATION(ped, item.first);
				j_components[std::to_string(item.first)] = tmp;
			}

			for (auto& item : props.items)
			{
				nlohmann::json tmp;
				tmp["drawable_id"] = PED::GET_PED_PROP_INDEX(ped, item.first, 0);
				tmp["texture_id"] = PED::GET_PED_PROP_TEXTURE_INDEX(ped, item.first);
				j_props[std::to_string(item.first)] = tmp;
			}

			j["components"] = j_components;
			j["props"] = j_props;
			j["model"] = model;

			auto path = CheckFolder(folder).GetFile(std::filesystem::u8path(fileName)).Path();
			std::ofstream o(path);
			if (!o) throw std::runtime_error("Falha ao abrir arquivo de traje para escrita");
			o << std::setw(4) << j << std::endl;
			o.close();
			if (!o) throw std::runtime_error("Falha ao gravar arquivo de traje");
			return true;
			}
			catch (const std::exception& e)
			{
				LOG(WARNING) << "Traje: " << e.what();
				Notifications::Show("Traje", "Não foi possível salvar o traje. Confira o nome e a permissão da pasta.", NotificationType::Error);
				return false;
			}
		}

		void OutfitEditor::RefreshList(std::string folderName, std::vector<std::string>& folders, std::vector<std::string>& files)
		{
			try
			{
			folders.clear();

			const auto file_path = CheckFolder();
			for (const auto& directory_entry : std::filesystem::directory_iterator(file_path.Path()))
				if (directory_entry.is_directory())
				{
					const auto name = directory_entry.path().filename().u8string();
					folders.emplace_back(name.begin(), name.end());
				}

			files.clear();

			const auto file_path2 = CheckFolder(folderName);
			for (const auto& directory_entry : std::filesystem::directory_iterator(file_path2.Path()))
			{
				auto ext = directory_entry.path().extension().string();
				for (auto& c : ext) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
				if (directory_entry.is_regular_file() && ext == ".json")
				{
					const auto name = directory_entry.path().filename().u8string();
					files.emplace_back(name.begin(), name.end());
				}
			}
			std::sort(folders.begin(), folders.end()); std::sort(files.begin(), files.end());
			}
			catch (const std::exception& e)
			{
				folders.clear(); files.clear();
				LOG(WARNING) << "Lista de trajes: " << e.what();
				Notifications::Show("Traje", "Não foi possível atualizar a lista de trajes.", NotificationType::Error);
			}
		}

	}
}
