"""Editor-Werkzeuge. init_unreal.py ruft start() beim Oeffnen des Projekts auf: baut fehlende oder veraltete Materialien, backt einmal die Welt und legt das Menue
"AETHERIA" an. Ohne diesen Schritt laeuft das Spiel auch, zeigt aber nur Eckpunktfarben."""
import os

import unreal

import aether_materials

WORLD = "/Game/Aetheria/World"
LIB = unreal.EditorAssetLibrary


def saved(name):
    folder = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Aetheria")
    os.makedirs(folder, exist_ok=True)
    return os.path.join(folder, name)


def bake(clean=True):
    """Backt fehlende Netze, speichert sie und entfernt solche, die keine Geometrie der Welt mehr beschreiben."""
    names = [str(n) for n in unreal.AetherBake.bake_world()]
    with unreal.ScopedSlowTask(max(1, len(names)), "AETHERIA: Netze werden gespeichert") as task:
        task.make_dialog(False)
        for n in names:
            task.enter_progress_frame(1, n)
            LIB.save_asset("%s/%s" % (WORLD, n), True)
    if clean and names:
        keep = set(names)
        for path in LIB.list_assets(WORLD, True, False):
            name = str(path).split("/")[-1].split(".")[0]
            if name.startswith("SM_") and name not in keep:  # nur eigene, erzeugte Netze
                LIB.delete_asset("%s/%s" % (WORLD, name))
    unreal.log("AETHERIA: %d Netze gebacken." % len(names))
    return len(names)


def first_start():
    built = aether_materials.build()
    # Der Merkzettel verhindert, dass ein Absturz beim Backen jeden weiteren Start mitreisst
    note = saved("backen_laeuft.txt")
    if os.path.exists(note):
        unreal.log_warning("AETHERIA: Das letzte Backen wurde nicht fertig. Neuer Versuch ueber das Menue AETHERIA.")
        return built
    if unreal.AetherBake.missing_meshes() > 0:
        with open(note, "w") as f:
            f.write("Backen gestartet")
        bake()
        os.remove(note)
    return built


def rebake():
    note = saved("backen_laeuft.txt")
    if os.path.exists(note):
        os.remove(note)
    return bake()


def menu():
    menus = unreal.ToolMenus.get()
    main = menus.find_menu("LevelEditor.MainMenu")
    if not main:
        return
    sub = main.add_sub_menu("Aetheria", "", "Aetheria", "AETHERIA")
    for name, label, tip, code in (
        ("Materialien", "Materialien neu bauen", "Erzeugt alle Materialien aus den Shadern in Shaders/.", "import aether_materials; aether_materials.build(True)"),
        ("Backen", "Welt backen", "Speichert die feste Welt als StaticMesh-Assets mit Distanzfeldern.", "import aether_editor; aether_editor.rebake()"),
    ):
        e = unreal.ToolMenuEntry(name=name, type=unreal.MultiBlockType.MENU_ENTRY)
        e.set_label(label)
        e.set_tool_tip(tip)
        e.set_string_command(unreal.ToolMenuStringCommandType.PYTHON, "", code)
        sub.add_menu_entry("Aetheria", e)
    menus.refresh_all_widgets()


def start():
    """Wartet, bis der Editor seine Assets kennt, und laeuft dann genau einmal."""
    state = {}

    def tick(_dt):
        if unreal.AssetRegistryHelpers.get_asset_registry().is_loading_assets():
            return
        unreal.unregister_slate_post_tick_callback(state["handle"])
        menu()
        first_start()

    state["handle"] = unreal.register_slate_post_tick_callback(tick)


def headless():
    """Fuer die Kommandozeile, etwa vor dem Packen (Aufruf in Docs/Unreal.md)."""
    aether_materials.build()
    return rebake()
