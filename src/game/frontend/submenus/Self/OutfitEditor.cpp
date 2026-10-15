#include "OutfitEditor.hpp"
#include "game/frontend/items/Items.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/backend/OrderedCallbacks.hpp"
#include "game/backend/Outfit.hpp"
#include "game/backend/OutfitValidation.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/Natives.hpp"
#include "core/util/Strings.hpp"
#include "misc/cpp/imgui_stdlib.h"
#include <mutex>

namespace YimMenu
{
	class OutfitEditorMenu
	{
		Outfit::OutfitComponents components{};
		Outfit::OutfitProps props{};
		std::vector<std::string> folders{}, files{};
		std::string folder{}, file{};
		char outfitName[64]{}, newFolder[50]{};
		bool ready = false, refreshing = false, listReady = false;
		int cachedPed = 0;
		std::uint32_t cachedModel = 0;
		std::chrono::steady_clock::time_point nextRefresh{};
		OrderedCallbacks actions;

	public:
		std::recursive_mutex mutex;
		bool CanUndo() { return ready && Outfit::OutfitEditor::HasUndoFor(cachedPed, cachedModel); }

		void QueueAction(std::function<void()> action)
		{
			if (actions.Push(std::move(action)))
				FiberPool::Push([this] {
					try { actions.Drain(); }
					catch (const std::exception& e)
					{
						std::lock_guard lock(mutex);
						ready = false; refreshing = false; listReady = false;
						LOG(WARNING) << "Editor de trajes: " << e.what();
						Notifications::Show("Traje", "Uma ação do editor falhou. Atualize o personagem e tente novamente.", NotificationType::Error);
					}
				});
		}

		void EnsureReady()
		{
			if (!refreshing && !(ready && ImGui::IsAnyItemActive()) && std::chrono::steady_clock::now() >= nextRefresh)
			{
				refreshing = true;
				QueueAction([this] {
					std::lock_guard lock(mutex);
					RefreshStats();
					refreshing = false;
					nextRefresh = std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
				});
			}
			if (!listReady) { listReady = true; QueueListRefresh(); }
		}

		void QueueListRefresh()
		{
			QueueAction([this, selectedFolder = folder] {
				std::lock_guard lock(mutex);
				if (selectedFolder != folder) return;
				Outfit::OutfitEditor::RefreshList(folder, folders, files);
				if (std::find(files.begin(), files.end(), file) == files.end()) file.clear();
			});
		}

		void QueueEdit(int id, Outfit::ComponentData item, bool isProp)
		{
			QueueAction([this, id, item, isProp, handle = cachedPed, model = cachedModel] {
				std::lock_guard lock(mutex);
				auto ped = Self::GetPed();
				if (!ped || ped.GetHandle() != handle || ped.GetModel() != model) { RefreshStats(); return; }
				Outfit::OutfitComponents changedComponents; changedComponents.items.clear();
				Outfit::OutfitProps changedProps; changedProps.items.clear();
				(isProp ? changedProps.items : changedComponents.items)[id] = item;
				Outfit::OutfitEditor::SetSelfOutfit(changedComponents, changedProps, true);
				RefreshStats();
			});
		}
		// refreshes the outfit editor data to current ped outfit
		void RefreshStats()
		{
			std::lock_guard lock(mutex);
			auto current = Self::GetPed();
			if (!current) { ready = false; cachedPed = 0; cachedModel = 0; Outfit::OutfitEditor::HasUndoFor(0, 0); return; }
			auto ped = current.GetHandle();
			cachedPed = ped; cachedModel = current.GetModel();
			for (auto& t : components.items)
			{
				auto& item = t.second;
				item.drawable_id = PED::GET_PED_DRAWABLE_VARIATION(ped, t.first);
				item.drawable_id_max = PED::GET_NUMBER_OF_PED_DRAWABLE_VARIATIONS(ped, t.first) - 1;
				item.texture_id = PED::GET_PED_TEXTURE_VARIATION(ped, t.first);
				item.texture_id_max = PED::GET_NUMBER_OF_PED_TEXTURE_VARIATIONS(ped, t.first, item.drawable_id) - 1;
				item.palette_var = PED::GET_PED_PALETTE_VARIATION(ped, t.first);
			}

			for (auto& t : props.items)
			{
				auto& item = t.second;
				item.drawable_id = PED::GET_PED_PROP_INDEX(ped, t.first, 0);
				item.drawable_id_max = PED::GET_NUMBER_OF_PED_PROP_DRAWABLE_VARIATIONS(ped, t.first) - 1;
				item.texture_id = PED::GET_PED_PROP_TEXTURE_INDEX(ped, t.first);
				item.texture_id_max = item.drawable_id < 0 ? -1 : PED::GET_NUMBER_OF_PED_PROP_TEXTURE_VARIATIONS(ped, t.first, item.drawable_id) - 1;
			}
			ready = true;
		}

		void RenderComponents()
		{
			ImGui::BeginGroup();
			for (auto& t : components.items)
			{
				auto& item = t.second;
				ImGui::BeginDisabled(!ready || item.drawable_id_max < 0);
				ImGui::SetNextItemWidth(120);
				if (ImGui::InputInt(std::format("{} [0,{}]##1", item.label, item.drawable_id_max).c_str(), &item.drawable_id))
				{
					Outfit::OutfitEditor::CheckBoundsDrawable(item, 0);
					auto changed = item; changed.texture_id = 0;
					QueueEdit(t.first, changed, false);
				}
				ImGui::EndDisabled();
			}
			ImGui::EndGroup();
		}

		void RenderComponentsTextures()
		{
			ImGui::BeginGroup();
			for (auto& t : components.items)
			{
				auto& item = t.second;
				ImGui::BeginDisabled(!ready || item.texture_id_max < 0);
				ImGui::SetNextItemWidth(120);
				if (ImGui::InputInt(std::format("{} TEX [0,{}]##2", item.label, item.texture_id_max).c_str(), &item.texture_id))
				{
					Outfit::OutfitEditor::CheckBoundsTexture(item, 0);
					QueueEdit(t.first, item, false);
				}
				ImGui::EndDisabled();
			}
			ImGui::EndGroup();
		}

		void RenderProps()
		{
			for (auto& t : props.items)
			{
				auto& item = t.second;
				ImGui::BeginDisabled(!ready);
				ImGui::SetNextItemWidth(120);
				if (ImGui::InputInt(std::format("{} [-1,{}]##3", item.label, item.drawable_id_max).c_str(), &item.drawable_id))
				{
					Outfit::OutfitEditor::CheckBoundsDrawable(item, -1);
					auto changed = item; changed.texture_id = item.drawable_id < 0 ? -1 : 0;
					QueueEdit(t.first, changed, true);
				}
				ImGui::EndDisabled();
			}
		}

		void RenderPropsTextures()
		{
			for (auto& t : props.items)
			{
				auto& item = t.second;
				ImGui::BeginDisabled(!ready || item.drawable_id < 0 || item.texture_id_max < 0);
				ImGui::SetNextItemWidth(120);
				if (ImGui::InputInt(std::format("{} TEX [0,{}]##4", item.label, item.texture_id_max).c_str(), &item.texture_id))
				{
					Outfit::OutfitEditor::CheckBoundsTexture(item, 0);
					QueueEdit(t.first, item, true);
				}
				ImGui::EndDisabled();
			}
		}

		void RenderOutfitList()
		{
			ImGui::BeginGroup();
			{
				// folders
				ImGui::SetNextItemWidth(300.f);
				if (ImGui::BeginCombo("", folder.empty() ? "Raiz" : folder.c_str()))
				{
					if (ImGui::Selectable("Raiz", folder == ""))
					{
						folder.clear();
						file.clear(); QueueListRefresh();
					}

					for (std::string folderName : folders)
						if (ImGui::Selectable(folderName.c_str(), folder == folderName))
						{
							folder = folderName;
							file.clear(); QueueListRefresh();
						}

					ImGui::EndCombo();
				}

				// files
				static std::string search;
				ImGui::SetNextItemWidth(300);
				if (ImGui::InputTextWithHint("###outfitname", "Buscar", &search))
					std::transform(search.begin(), search.end(), search.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
				if (ImGui::BeginListBox("##saved_outfits", ImVec2(300, 300)))
				{
					for (const auto& pair : files)
					{
						std::string pair_lower = pair;
						std::transform(pair_lower.begin(), pair_lower.end(), pair_lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
						if (pair_lower.contains(search))
						{
							auto fileName = pair.c_str();
							if (ImGui::Selectable(fileName, file == pair, ImGuiSelectableFlags_AllowItemOverlap))
								file = pair;
						}
					}
					ImGui::EndListBox();
				}
			}
			ImGui::EndGroup();
		}

		void RenderSaveButton(bool saveToNewFolder)
		{
			if (ImGui::Button("Salvar traje"))
			{
				const auto fileName = TrimString(outfitName);
				const auto createdFolder = TrimString(newFolder);
				const auto destination = Outfit::OutfitSaveFolder(folder, createdFolder, saveToNewFolder);
				QueueAction([this, fileName, createdFolder, destination, previousFolder = folder, saveToNewFolder] {
					std::lock_guard lock(mutex);
					if (!fileName.size())
					{
						Notifications::Show("Traje", "Nome do arquivo vazio!", NotificationType::Warning);
						return;
					}

					if (!Outfit::OutfitEditor::SaveOutfit(fileName, destination)) return;
					if (TrimString(outfitName) == fileName) outfitName[0] = '\0';

					if (saveToNewFolder)
					{
						if (folder == previousFolder) folder = destination;
						if (TrimString(newFolder) == createdFolder) newFolder[0] = '\0';
					}

					Outfit::OutfitEditor::RefreshList(folder, folders, files);
				});
			}
		};

		void RenderOutfitListControls()
		{
			ImGui::BeginGroup();
			{
				if (ImGui::Button("Atualizar lista"))
					QueueListRefresh();
				ImGui::Spacing();
				static bool applyHair = false;
				ImGui::Checkbox("Aplicar cabelo", &applyHair);
				ImGui::Spacing();
				ImGui::BeginDisabled(file.empty() || !ready);
				if (ImGui::Button("Aplicar traje selecionado"))
				{
					QueueAction([this, selectedFolder = folder, selectedFile = file, includeHair = applyHair] {
						std::lock_guard lock(mutex);
						Outfit::OutfitEditor::ApplyOutfitFromJson(selectedFolder, selectedFile, includeHair);
						RefreshStats();
					});
					applyHair = false;
				}
				ImGui::EndDisabled();

				ImGui::Spacing();

				// save outfit
				ImGui::Text("Nome do traje");
				ImGui::SameLine();
				ImGui::SetNextItemWidth(250);
				ImGui::InputText("##filename", outfitName, IM_ARRAYSIZE(outfitName));

				if (folder.empty())
				{
					ImGui::Text("Nome da pasta");
					ImGui::SameLine();
					ImGui::SetNextItemWidth(250);
					ImGui::InputText("##foldername", newFolder, IM_ARRAYSIZE(newFolder));
					RenderSaveButton(true);
				}
				else
					RenderSaveButton(false);
			}
			ImGui::EndGroup();
		}
	};

	std::shared_ptr<Category> CreateOutfitsMenu()
	{
		static OutfitEditorMenu editor{};
		auto category = std::make_shared<Category>("Outfit Editor");

		category->AddItem(std::make_shared<ImGuiItem>([] {
			std::lock_guard lock(editor.mutex);
			editor.EnsureReady();
			if (ImGui::Button("Atualizar estat\u00edsticas"))
				editor.QueueAction([] {
					editor.RefreshStats();
				});
			ImGui::SameLine();
			if (ImGui::Button("Traje aleat\u00f3rio"))
				editor.QueueAction([] {
					std::lock_guard lock(editor.mutex);
					if (Outfit::OutfitEditor::CaptureUndoPoint()) Self::GetPed().RandomizeOutfit2();
					editor.RefreshStats();
				});

			ImGui::SameLine();
			ImGui::BeginDisabled(!editor.CanUndo());
			if (ImGui::Button("Desfazer alteração do traje"))
				editor.QueueAction([] {
					std::lock_guard lock(editor.mutex);
					if (!Outfit::OutfitEditor::UndoLastChange())
						Notifications::Show("Traje", "Não foi possível desfazer para este personagem.", NotificationType::Warning);
					editor.RefreshStats();
				});
			ImGui::EndDisabled();
			editor.RenderComponents();
			ImGui::SameLine();
			editor.RenderComponentsTextures();
			ImGui::SameLine();
			ImGui::BeginGroup();
			{
				editor.RenderProps();
				ImGui::Spacing();
				editor.RenderPropsTextures();
			}
			ImGui::EndGroup();

			ImGui::Spacing();

			editor.RenderOutfitList();
			ImGui::SameLine();
			editor.RenderOutfitListControls();
		}));

		return category;
	}
}
