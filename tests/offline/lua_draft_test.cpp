#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <iostream>
#include "../../src/game/frontend/submenus/Settings/LuaDraft.hpp"

void check(bool ok, const char* name)
{
	if (!ok) throw std::runtime_error(name);
	std::cout << "PASS " << name << '\n';
}

template<typename Action>
bool rejected(Action action)
{
	try { action(); }
	catch (const std::exception&) { return true; }
	return false;
}

int main(int argc, char** argv)
{
	if (argc != 2) return 2;
	using YimMenu::LuaDraft;
	namespace fs = std::filesystem;
	const auto fixture = fs::canonical(argv[1]);
	const auto root = fixture / "scripts";
	fs::create_directory(root);
	check(LuaDraft::FileName("Minha missao.lua") == "Minha missao.lua"
		&& LuaDraft::FileName("novo_2") == "novo_2.lua", "Lua draft names retain one .lua extension");
	check(rejected([] { LuaDraft::FileName("../escape"); })
		&& rejected([] { LuaDraft::FileName("C:\\escape"); })
		&& rejected([] { LuaDraft::FileName("x:stream"); })
		&& rejected([] { LuaDraft::FileName(" script "); }), "Lua draft names reject traversal, streams and ambiguous spaces");
	check(rejected([] { LuaDraft::FileName("CON.lua"); })
		&& rejected([] { LuaDraft::FileName("lpt9"); })
		&& rejected([] { LuaDraft::FileName("nul"); }), "Lua draft names reject Windows devices");
	LuaDraft draft;
	const std::string initial = "-- Script pessoal\nlocal nome = 'miss\xc3\xa3o'\n";
	const auto path = draft.Save(root, "missao", initial);
	check(path == root / "disabled" / "missao.lua" && LuaDraft::Read(path) == initial,
		"saving new Lua draft creates a disabled UTF-8 script without execution");
	check(!draft.Dirty(initial) && draft.Dirty(initial + "\n"), "Lua draft tracks saved content for discard confirmation");
	LuaDraft other;
	check(rejected([&] { other.Save(root, "missao", "replacement"); }) && LuaDraft::Read(path) == initial,
		"new Lua draft never silently overwrites an existing script");
	std::string opened = "unchanged";
	other.Open(root, path, opened);
	check(opened == initial && other.Path() == path, "existing Lua script opens with original content and path");
	other.Save(root, "unused", initial + "return 1\n");
	check(LuaDraft::Read(path) == initial + "return 1\n", "saving an opened Lua script atomically replaces its own file");
	check(rejected([&] { draft.Save(root, "unused", "stale replacement"); })
		&& LuaDraft::Read(path) == initial + "return 1\n", "Lua draft detects external edits and preserves newer content");
	const auto lock = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
	check(lock != INVALID_HANDLE_VALUE, "Lua draft fixture locks the existing script");
	const bool blocked = rejected([&] { other.Save(root, "unused", "blocked replacement"); });
	CloseHandle(lock);
	check(blocked && LuaDraft::Read(path) == initial + "return 1\n", "failed Lua replacement leaves original file intact");
	bool clean = true;
	for (const auto& entry : fs::recursive_directory_iterator(root))
		if (entry.path().extension() == ".tmp") clean = false;
	check(clean, "Lua draft temporary files are removed after failed writes");
	check(rejected([&] { LuaDraft{}.Save(root, "big", std::string(LuaDraft::MaxSize + 1, 'x')); })
		&& rejected([&] { LuaDraft{}.Save(root, "binary", std::string("a\0b", 3)); }),
		"Lua draft refuses oversized and binary content");
	const auto outside = fixture / "outside.lua";
	{ std::ofstream file(outside); file << "return 4"; }
	check(rejected([&] { other.Open(root, outside, opened); }) && other.Path() == path,
		"Lua editor cannot open files outside its scripts directory");
	fs::create_directory(root / "include");
	const auto library = root / "include" / "library.lua";
	{ std::ofstream file(library); file << "return 5"; }
	check(rejected([&] { other.Open(root, library, opened); }), "Lua editor preserves include libraries");
	const auto big = root / "oversized.lua";
	{ std::ofstream file(big); file << std::string(LuaDraft::MaxSize + 1, 'x'); }
	check(rejected([&] { other.Open(root, big, opened); }) && other.Path() == path,
		"failed oversized open preserves the current editor draft");
	other.Save(root, "unused", "return 6\n");
	check(LuaDraft::Read(path) == "return 6\n", "Lua editor can save again after a failed replacement");
}
