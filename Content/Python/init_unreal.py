"""Laeuft automatisch, wenn der Unreal Editor das Projekt oeffnet."""
import unreal

import aether_editor

if "-run=" not in unreal.SystemLibrary.get_command_line().lower():  # Packen und andere Kommandozeilenlaeufe aendern keine Assets
    aether_editor.start()
