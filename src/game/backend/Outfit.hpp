#pragma once
#include "core/filemgr/FileMgr.hpp"
#include <unordered_map>
#include <map>

namespace YimMenu
{
	namespace Outfit
	{
		struct ComponentData
		{
			std::string label;
			int drawable_id = 0;
			int texture_id = 0;
			int palette_var = -1;
			int drawable_id_max = 0;
			int texture_id_max = 0;
		};

		struct OutfitComponents
		{
			std::map<int, ComponentData> items = {
			    {1, {"Máscara"}},
			    {2, {"Cabelo"}},
			    {3, {"Tronco"}},
			    {4, {"Pernas"}},
			    {5, {"Mochila"}},
			    {6, {"Sapatos"}},
			    {7, {"Acessórios"}},
			    {8, {"Camiseta"}},
			    {9, {"Colete"}},
			    {10, {"Estampas"}},
			    {11, {"Parte de cima"}}};
		};

		struct OutfitProps
		{
			std::map<int, ComponentData> items = {
			    {0, {"Chapéus"}},
			    {1, {"Óculos"}},
			    {2, {"Brincos"}},
			    {6, {"Relógios"}},
			    {7, {"Pulseiras"}}};
		};

        class OutfitEditor {
            
            public: 

            static bool SetSelfOutfit(OutfitComponents components, OutfitProps props, bool applyHair, bool recordUndo = true);
            static bool CaptureUndoPoint();
            static bool UndoLastChange();
            static bool HasUndoFor(int handle, std::uint32_t model);

            // json
            static Folder CheckFolder(std::string folderName = "");
            static bool ApplyOutfitFromJson(std::string folderName, std::string fileName, bool applyHair);
            static bool SaveOutfit(std::string fileName, std::string folder);
			static void RefreshList(std::string folderName, std::vector<std::string>& folders, std::vector<std::string>& files);

            // check & fix bounds
            static void CheckBoundsDrawable(ComponentData& item, const int lower);
            static void CheckBoundsTexture(ComponentData& item, const int lower);
        };
	}
}
