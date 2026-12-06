#SingleInstance Force
#Persistent

; Hotkey Win+T
#t::

    ; Zwischenablage sichern
    ClipSaved := ClipboardAll

    ; Zwischenablage leeren
    phoneNumber := ""
    Clipboard := ""

    ; Markierten Text kopieren
    Send, ^c
    ClipWait, 1

    ; Telefonnummer holen
    phoneNumber := Clipboard

    ; Nur starten wenn etwas kopiert wurde
    if (phoneNumber != "")
    {
        Run, "C:\Program Files (x86)\Telefonie\AnrufProgramm.exe" "%phoneNumber%"
    }

    ; Zwischenablage wiederherstellen
    Clipboard := ClipSaved

return