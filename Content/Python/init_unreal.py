"""Laeuft automatisch, wenn der Unreal Editor das Projekt oeffnet."""
import unreal

import aether_editor

cmd = unreal.SystemLibrary.get_command_line().lower()
if "-run=" not in cmd and "-game" not in cmd.split():  # Packen, Kommandozeile und das Spiel selbst aendern keine Assets
    aether_editor.start()
