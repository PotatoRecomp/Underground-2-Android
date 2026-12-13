// Text the recomp adds in French, German, Italian, Spanish, Indonesian and Portuguese: Double Agent recomp's wording where the
// English is the same, in sentence case with German's nouns capitalized; the panel's rows and the game's menu show it
// in capitals. Indonesian has no game strings on any disc: the game's own text is translated apart (src/game/language.cpp).
#include <algorithm>
#include <cctype>
#include <iterator>
#include <map>
#include <mutex>

#include "common/options.h"
#include "common/translations.h"

namespace {

// in game::kLanguages order after int; an empty one (the touch rows the other languages lack) stays English
struct Entry {
    std::string_view english;
    std::u16string_view text[5];
};
constexpr Entry kEntries[] = {
    // the settings pages and their sections
    {"GENERAL", {u"Général", u"Allgemein", u"Generale", u"General", u"Umum"}},
    {"DISPLAY", {u"Affichage", u"Anzeige", u"Video", u"Pantalla", u"Tampilan"}},
    {"GRAPHICS", {u"Graphismes", u"Grafik", u"Grafica", u"Gráficos", u"Grafis"}},
    {"PRESS A KEY", {u"Appuyez sur une touche", u"Taste drücken", u"Premi un tasto", u"Pulsa una tecla", u"Tekan tombol"}},
    {"UNBOUND", {u"Non assigné", u"Nicht belegt", u"Non assegnato", u"Sin asignar", u"Belum diatur"}},
    {"TOUCH", {{}, {}, {}, {}, u"Sentuh"}},
    {"DRAG TO MOVE, PINCH OR - + TO RESIZE", {{}, {}, {}, {}, u"Seret untuk memindah, cubit atau - + untuk mengubah ukuran"}},
    {"EDITING RACE CONTROLS", {{}, {}, {}, {}, u"Mengedit kontrol balapan"}},
    {"EDITING MENU CONTROLS", {{}, {}, {}, {}, u"Mengedit kontrol menu"}},
    {"RACE", {{}, {}, {}, {}, u"Balapan"}},
    {"MENU", {{}, {}, {}, {}, u"Menu"}},
    {"PRESET", {u"Préréglage", u"Voreinstellung", u"Preimpostazione", u"Preajuste", u"Preset"}},
    {"CUSTOM", {u"Personnalisé", u"Benutzerdefiniert", u"Personalizzato", u"Personalizado", u"Kustom"}},
    {"MODERN (R2 GAS)", {u"Moderne (R2 gaz)", u"Modern (R2 Gas)", u"Moderno (R2 gas)", u"Moderno (R2 gas)", u"Modern (R2 gas)"}},
    {"RESET TO DEFAULTS", {u"Rétablir les valeurs par défaut", u"Auf Standard zurücksetzen", u"Ripristina predefiniti", u"Restablecer valores", u"Kembalikan ke bawaan"}},
    {"EXIT GAME", {u"Quitter le jeu", u"Spiel beenden", u"Esci dal gioco", u"Salir del juego", u"Keluar game"}},
    {"SHIFTING", {u"Changement de vitesse", u"Schalten", u"Cambio marcia", u"Cambio de marcha", u"Transmisi"}},
    {"GEAR LEVER", {u"Levier de vitesse", u"Schalthebel", u"Leva del cambio", u"Palanca de cambios", u"Tuas gigi"}},
    {"VIBRATION", {u"Vibration", u"Vibration", u"Vibrazione", u"Vibración", u"Getaran"}},
    {"X / Y BUTTONS", {u"Boutons X / Y", u"Tasten X / Y", u"Pulsanti X / Y", u"Botones X / Y", u"Tombol X / Y"}},
    {"DRAG TACHOMETER", {u"Compte-tours (drag)", u"Drehzahlmesser (Drag)", u"Contagiri (drag)", u"Tacómetro (drag)", u"Takometer drag"}},
    {"SPEEDOMETER", {u"Compteur de vitesse", u"Tachometer", u"Tachimetro", u"Velocímetro", u"Spidometer"}},
    {"MINIMAP", {u"Mini-carte", u"Minikarte", u"Minimappa", u"Minimapa", u"Peta mini"}},
    {"RACE INFO", {u"Infos de course", u"Renninfo", u"Info gara", u"Info de carrera", u"Info balapan"}},
    {"QUALITY", {u"Qualité", u"Qualität", u"Qualità", u"Calidad", u"Kualitas"}},
    {"PERFORMANCE", {u"Performances", u"Leistung", u"Prestazioni", u"Rendimiento", u"Performa"}},
    {"TOUCH CONTROLS", {u"Commandes tactiles", u"Touch-Steuerung", u"Comandi touch", u"Controles táctiles", u"Kontrol sentuh"}},
    {"UPDATES", {u"Mises à jour", u"Updates", u"Aggiornamenti", u"Actualizaciones", u"Pembaruan"}},
    {"CONTROLS", {{}, {}, {}, {}, u"Kontrol"}},

    // the settings rows
    {"RESOLUTION", {u"Résolution", u"Auflösung", u"Risoluzione", u"Resolución", u"Resolusi"}},
    {"RENDER RESOLUTION", {u"Résolution de rendu", u"Render-Auflösung", u"Risoluzione di rendering", u"Resolución de renderizado", u"Resolusi render"}},
    {"VERTICAL SYNC", {u"Synchro verticale", u"V-Sync", u"Sincronia verticale", u"Sincronismo vertical", u"Sinkronisasi vertikal"}},
    {"MAX FRAME RATE", {u"Images par seconde max.", u"Max. Bildrate", u"Frame rate massimo", u"Fotogramas por segundo máx.", u"Frame rate maks."}},
    {"FOG", {u"Brouillard", u"Nebel", u"Nebbia", u"Niebla", u"Kabut"}},
    {"RAIN", {u"Pluie", u"Regen", u"Pioggia", u"Lluvia", u"Hujan"}},
    {"PARTICLES", {u"Particules", u"Partikel", u"Particelle", u"Partículas", u"Partikel"}},
    {"ROAD REFLECTIONS", {u"Reflets de la route", u"Straßenreflexionen", u"Riflessi della strada", u"Reflejos de la carretera", u"Pantulan jalan"}},
    {"FULL", {u"Complet", u"Voll", u"Pieno", u"Completo", u"Penuh"}},
    {"SHADER PRELOADING", {u"Préchargement des shaders", u"Shader vorladen", u"Precaricamento shader", u"Precarga de shaders", u"Muat shader di awal"}},
    {"CHEATS", {u"Triche", u"Cheats", u"Trucchi", u"Trucos", u"Cheat"}},
    {"MAX CASH", {u"Argent max.", u"Max. Geld", u"Soldi max", u"Dinero máx.", u"Uang maks."}},
    {"INFINITE NITROUS", {u"Nitro infini", u"Unendlich Nitro", u"Nitro infinito", u"Nitro infinito", u"Nitro tak terbatas"}},
    {"GHOST CARS", {u"Voitures fantômes", u"Geisterautos", u"Auto fantasma", u"Coches fantasma", u"Mobil hantu"}},
    {"MAX DRIFT POINTS", {u"Points de drift max.", u"Max. Driftpunkte", u"Punti drift max", u"Puntos de drift máx.", u"Poin drift maks."}},
    {"UNLOCK ALL", {u"Tout débloquer", u"Alles freischalten", u"Sblocca tutto", u"Desbloquear todo", u"Buka semua"}},
    {"AUTO SHIFT IN DRAG", {u"Passage auto en drag", u"Auto-Schalten im Drag", u"Cambio automatico nel drag", u"Cambio automático en drag", u"Gigi otomatis di drag"}},
    {"MAX", {u"Max", u"Max", u"Max", u"Máx", u"Maks"}},
    {"GLOW", {u"Halo lumineux", u"Leuchten", u"Bagliore", u"Resplandor", u"Efek cahaya"}},
    {"MOTION BLUR", {u"Flou de mouvement", u"Bewegungsunschärfe", u"Sfocatura di movimento", u"Desenfoque de movimiento", u"Blur gerak"}},
    {"ASPECT RATIO", {{}, {}, {}, {}, u"Rasio aspek"}},
    {"FULL SCREEN", {{}, {}, {}, {}, u"Layar penuh"}},
    {"SCREEN FILTER", {{}, {}, {}, {}, u"Filter layar"}},
    {"SHARPEN", {{}, {}, {}, {}, u"Pertajam"}},
    {"VIVID", {{}, {}, {}, {}, u"Warna cerah"}},
    {"FPS COUNTER POSITION", {u"Position du compteur", u"Position der FPS-Anzeige", u"Posizione contatore FPS", u"Posición del contador", u"Posisi penghitung FPS"}},
    {"SHOW CPU / GPU USAGE", {u"Afficher l'utilisation CPU / GPU", u"CPU- / GPU-Auslastung anzeigen", u"Mostra utilizzo CPU / GPU", u"Mostrar uso de CPU / GPU", u"Tampilkan penggunaan CPU / GPU"}},
    {"SHOW TEMPERATURES", {u"Afficher les températures", u"Temperaturen anzeigen", u"Mostra temperature", u"Mostrar temperaturas", u"Tampilkan suhu"}},
    {"TOP CENTER", {u"En haut au centre", u"Oben mittig", u"In alto al centro", u"Arriba al centro", u"Atas tengah"}},
    {"TOP LEFT", {u"En haut à gauche", u"Oben links", u"In alto a sinistra", u"Arriba a la izquierda", u"Kiri atas"}},
    {"TOP RIGHT", {u"En haut à droite", u"Oben rechts", u"In alto a destra", u"Arriba a la derecha", u"Kanan atas"}},
    {"BOTTOM LEFT", {u"En bas à gauche", u"Unten links", u"In basso a sinistra", u"Abajo a la izquierda", u"Kiri bawah"}},
    {"BOTTOM CENTER", {u"En bas au centre", u"Unten mittig", u"In basso al centro", u"Abajo al centro", u"Bawah tengah"}},
    {"BOTTOM RIGHT", {u"En bas à droite", u"Unten rechts", u"In basso a destra", u"Abajo a la derecha", u"Kanan bawah"}},
    {"FPS COUNTER STYLE", {u"Style du compteur", u"Stil der FPS-Anzeige", u"Stile contatore FPS", u"Estilo del contador", u"Gaya penghitung FPS"}},
    {"SIMPLE", {u"Simple", u"Einfach", u"Semplice", u"Simple", u"Sederhana"}},
    {"DETAILED", {u"Détaillé", u"Detailliert", u"Dettagliato", u"Detallado", u"Detail"}},
    {"FPS COUNTER", {u"Compteur d'images par seconde", u"FPS-Anzeige", u"Contatore FPS", u"Contador de FPS", u"Penghitung FPS"}},
    {"ANISOTROPIC FILTERING", {u"Filtrage anisotropique", u"Anisotropische Filterung", u"Filtro anisotropico", u"Filtro anisotrópico", u"Filter anisotropik"}},
    {"LANGUAGE", {u"Langue", u"Sprache", u"Lingua", u"Idioma", u"Bahasa"}},
    {"AUDIO OUTPUT", {u"Sortie audio", u"Audioausgabe", u"Uscita audio", u"Salida de audio", u"Keluaran audio"}},
    {"SELECT", {u"Choisir", u"Auswählen", u"Scegli", u"Elegir", u"Pilih"}},
    {"CONTRIBUTORS", {u"Contributeurs", u"Mitwirkende", u"Collaboratori", u"Colaboradores", u"Kontributor"}},
    {"LINUX AND CINEMATIC MODE", {u"Linux et mode cinématique", u"Linux und Kinomodus", u"Linux e modalità cinematica", u"Linux y modo cinemático", u"Linux dan mode sinematik"}},
    {"CONTROLLER SETTINGS", {u"Réglages de la manette", u"Controller-Einstellungen", u"Impostazioni controller", u"Ajustes del mando", u"Pengaturan controller"}},
    {"LANDSCAPE ORIENTATION", {u"Orientation paysage", u"Querformat", u"Orientamento orizzontale", u"Orientación horizontal", u"Orientasi landscape"}},
    {"RESTART", {u"Recommencer", u"Neu starten", u"Ricomincia", u"Reiniciar", u"Ulangi dari awal"}},
    {"CONTROLS OPACITY", {{}, {}, {}, {}, u"Transparansi kontrol"}},
    {"STICK MODE", {{}, {}, {}, {}, u"Mode analog"}},
    {"FLOATING", {{}, {}, {}, {}, u"Mengambang"}},
    {"FIXED", {{}, {}, {}, {}, u"Tetap"}},
    {"CONTROLS SIZE", {{}, {}, {}, {}, u"Ukuran kontrol"}},
    {"EDIT CONTROLS POSITION", {{}, {}, {}, {}, u"Ubah posisi kontrol"}},
    {"STEERING", {{}, {}, {}, {}, u"Kemudi"}},
    {"ARROWS", {{}, {}, {}, {}, u"Panah"}},
    {"WHEEL", {{}, {}, {}, {}, u"Setir"}},
    {"TILT", {{}, {}, {}, {}, u"Miringkan HP"}},
    {"TILT ANGLE", {{}, {}, {}, {}, u"Sudut kemiringan"}},
    {"CREDITS", {u"Crédits", u"Mitwirkende", u"Crediti", u"Créditos", u"Kredit"}},
    {"ANDROID PORT", {u"Portage Android", u"Android-Portierung", u"Porting Android", u"Port de Android", u"Port Android"}},
    {"RECOMPILER AND RUNTIME", {u"Recompilateur et runtime", u"Recompiler und Laufzeit", u"Ricompilatore e runtime", u"Recompilador y runtime", u"Recompiler dan runtime"}},
    {"LIBRARIES", {u"Bibliothèques", u"Bibliotheken", u"Librerie", u"Bibliotecas", u"Pustaka"}},
    {"XBOX REFERENCES", {u"Références Xbox", u"Xbox-Referenzen", u"Riferimenti Xbox", u"Referencias de Xbox", u"Referensi Xbox"}},
    {"SUPPORT", {u"Soutenir", u"Unterstützen", u"Supporta", u"Apoyar", u"Dukungan"}},
    {"DONATE", {u"Faire un don", u"Spenden", u"Dona", u"Donar", u"Donasi"}},

    // their values
    {"FULLSCREEN", {u"Plein écran", u"Vollbild", u"Schermo intero", u"Pantalla completa", u"Layar penuh"}},
    {"WINDOWED", {u"Fenêtré", u"Fenster", u"Finestra", u"Ventana", u"Jendela"}},
    {"BORDERLESS", {u"Fenêtré sans bordure", u"Randloses Fenster", u"Finestra senza bordi", u"Ventana sin bordes", u"Jendela tanpa bingkai"}},
    {"ON", {u"Oui", u"Ein", u"Sì", u"Sí", u"Aktif"}},
    {"OFF", {u"Non", u"Aus", u"No", u"No", u"Mati"}},
    {"UNLIMITED", {u"Illimité", u"Unbegrenzt", u"Illimitato", u"Ilimitado", u"Tanpa batas"}},
    {"REFRESH RATE", {u"Fréquence de rafraîchissement", u"Bildwiederholfrequenz", u"Frequenza di aggiornamento", u"Frecuencia de actualización", u"Refresh rate layar"}},
    {"AUTOMATIC", {u"Automatique", u"Automatisch", u"Automatico", u"Automático", u"Otomatis"}},
    {"GAME DEFAULT", {u"Par défaut du jeu", u"Spielstandard", u"Predefinito del gioco", u"Predeterminado del juego", u"Bawaan game"}},
    {"NOT SUPPORTED", {u"Non pris en charge", u"Nicht unterstützt", u"Non supportato", u"No compatible", u"Tidak didukung"}},
    {"MONO", {u"Mono", u"Mono", u"Mono", u"Mono", u"Mono"}},
    {"2.0 STEREO", {u"2.0 Stéréo", u"2.0 Stereo", u"2.0 Stereo", u"2.0 Estéreo", u"2.0 Stereo"}},
    {"5.1 SURROUND", {u"5.1 Surround", u"5.1 Surround", u"5.1 Surround", u"5.1 Envolvente", u"5.1 Surround"}},
    {"(DEFAULT)", {u"(par défaut)", u"(Standard)", u"(predefinito)", u"(por defecto)", u"(bawaan)"}},
    {"(RESTART)", {u"(redémarrage)", u"(Neustart)", u"(riavvio)", u"(reinicio)", u"(mulai ulang)"}},
    {"ENGLISH", {u"Anglais", u"Englisch", u"Inglese", u"Inglés", u"Inggris"}},
    {"FRENCH", {u"Français", u"Französisch", u"Francese", u"Francés", u"Prancis"}},
    {"GERMAN", {u"Allemand", u"Deutsch", u"Tedesco", u"Alemán", u"Jerman"}},
    {"ITALIAN", {u"Italien", u"Italienisch", u"Italiano", u"Italiano", u"Italia"}},
    {"SPANISH", {u"Espagnol", u"Spanisch", u"Spagnolo", u"Español", u"Spanyol"}},
    // its own name in every language, so it can be found from any of them
    {"INDONESIAN", {u"Bahasa Indonesia", u"Bahasa Indonesia", u"Bahasa Indonesia", u"Bahasa Indonesia", u"Bahasa Indonesia"}},
    {"DUTCH", {u"Nederlands", u"Nederlands", u"Nederlands", u"Nederlands", u"Nederlands"}},
    {"SWEDISH", {u"Svenska", u"Svenska", u"Svenska", u"Svenska", u"Svenska"}},
    {"DANISH", {u"Dansk", u"Dansk", u"Dansk", u"Dansk", u"Dansk"}},
    {"PORTUGUESE", {u"Português", u"Português", u"Português", u"Português", u"Português"}},
    {"OPEN", {{}, {}, {}, {}, u"Buka"}},
    {"CHECK FOR UPDATES", {u"Rechercher des mises à jour", u"Nach Updates suchen", u"Cerca aggiornamenti", u"Buscar actualizaciones", u"Cek pembaruan"}},
    {"CHECK", {u"Rechercher", u"Suchen", u"Cerca", u"Buscar", u"Cek"}},
    {"DEFAULT", {{}, {}, {}, {}, u"Bawaan"}},

    {"SETTINGS PANEL", {u"Panneau des paramètres", u"Einstellungsmenü", u"Pannello impostazioni", u"Panel de configuración", u"Panel pengaturan"}},

    // the Xbox pad's inputs, the KEYBOARD and CONTROLLER pages' rows
    {"BLACK", {{}, {}, {}, {}, u"Tombol hitam"}},
    {"WHITE", {{}, {}, {}, {}, u"Tombol putih"}},
    {"LEFT TRIGGER", {{}, {}, {}, {}, u"Trigger kiri"}},
    {"RIGHT TRIGGER", {{}, {}, {}, {}, u"Trigger kanan"}},
    {"DPAD UP", {{}, {}, {}, {}, u"D-pad atas"}},
    {"DPAD DOWN", {{}, {}, {}, {}, u"D-pad bawah"}},
    {"DPAD LEFT", {{}, {}, {}, {}, u"D-pad kiri"}},
    {"DPAD RIGHT", {{}, {}, {}, {}, u"D-pad kanan"}},
    {"LEFT THUMB", {{}, {}, {}, {}, u"Tekan analog kiri"}},
    {"RIGHT THUMB", {{}, {}, {}, {}, u"Tekan analog kanan"}},
    {"LEFT STICK UP", {{}, {}, {}, {}, u"Analog kiri atas"}},
    {"LEFT STICK DOWN", {{}, {}, {}, {}, u"Analog kiri bawah"}},
    {"LEFT STICK LEFT", {{}, {}, {}, {}, u"Analog kiri ke kiri"}},
    {"LEFT STICK RIGHT", {{}, {}, {}, {}, u"Analog kiri ke kanan"}},
    {"RIGHT STICK UP", {{}, {}, {}, {}, u"Analog kanan atas"}},
    {"RIGHT STICK DOWN", {{}, {}, {}, {}, u"Analog kanan bawah"}},
    {"RIGHT STICK LEFT", {{}, {}, {}, {}, u"Analog kanan ke kiri"}},
    {"RIGHT STICK RIGHT", {{}, {}, {}, {}, u"Analog kanan ke kanan"}},

    // a hint's "PRESS (A) :" with the key in place of the button
    {"PRESS", {u"Appuyez sur", u"Drücke", u"Premi", u"Pulsa", u"Tekan"}},

    // the F10 panel's own
    {"SETTINGS", {u"Paramètres", u"Einstellungen", u"Impostazioni", u"Configuración", u"Pengaturan"}},
    {"BACK", {u"Retour", u"Zurück", u"Indietro", u"Atrás", u"Kembali"}},
    {"DEFAULTS", {u"Par défaut", u"Standard", u"Predefiniti", u"Por defecto", u"Bawaan"}},
    {"MOUSE", {u"Souris", u"Maus", u"Mouse", u"Ratón", u"Mouse"}},
    {"KEYBOARD", {u"Clavier", u"Tastatur", u"Tastiera", u"Teclado", u"Keyboard"}},
    {"Press a key or mouse button to bind, Escape cancels", {u"Appuyez sur une touche ou un bouton de souris, Échap pour annuler", u"Taste oder Maustaste drücken, Escape bricht ab", u"Premi un tasto o un pulsante del mouse, Esc per annullare", u"Pulsa una tecla o un botón del ratón, Escape para cancelar", u"Tekan tombol keyboard atau mouse untuk mengatur, Escape untuk batal"}},
    {"Right click or Delete clears the key", {u"Clic droit ou Suppr pour effacer la touche", u"Rechtsklick oder Entf löscht die Taste", u"Clic destro o Canc per cancellare il tasto", u"Clic derecho o Supr para borrar la tecla", u"Klik kanan atau Delete untuk menghapus tombol"}},
    {"CONTROLLER", {u"Manette", u"Controller", u"Controller", u"Mando", u"Controller"}},
    {"PRESS A BUTTON", {u"Appuyez sur un bouton", u"Taste drücken", u"Premi un pulsante", u"Pulsa un botón", u"Tekan tombol"}},
    {"Press a button on the controller to bind, wait 5 seconds to cancel", {u"Appuyez sur un bouton de la manette, attendez 5 secondes pour annuler", u"Controller-Taste drücken, 5 Sekunden warten bricht ab", u"Premi un pulsante del controller, attendi 5 secondi per annullare", u"Pulsa un botón del mando, espera 5 segundos para cancelar", u"Tekan tombol di controller untuk mengatur, tunggu 5 detik untuk batal"}},
    {"Right click or Delete restores the default", {u"Clic droit ou Suppr pour rétablir la valeur par défaut", u"Rechtsklick oder Entf stellt den Standard wieder her", u"Clic destro o Canc per ripristinare il predefinito", u"Clic derecho o Supr para restaurar el predeterminado", u"Klik kanan atau Delete untuk kembali ke bawaan"}},

    // the touch layout editor
    {"RESET", {{}, {}, {}, {}, u"Atur ulang"}},
    {"CANCEL", {{}, {}, {}, {}, u"Batal"}},
    {"HIDE", {{}, {}, {}, {}, u"Sembunyikan"}},
    {"SHOW", {{}, {}, {}, {}, u"Tampilkan"}},
    {"DONE", {{}, {}, {}, {}, u"Selesai"}},

    // the message boxes before the game runs (native/). Whole sentences need every language: one with no text in
    // a language would have its words swapped one by one ("GAME", "ON", ...)
    {"is a different release of the game than this build was made from, and will most likely crash.\n\nStart it "
     "anyway?",
     {u"est une autre version du jeu que celle de cette build, et plantera très probablement.\n\nLe lancer quand "
      u"même ?",
      u"ist eine andere Version des Spiels als die, aus der dieser Build gemacht wurde, und stürzt sehr "
      u"wahrscheinlich ab.\n\nTrotzdem starten?",
      u"è una versione del gioco diversa da quella di questa build, e molto probabilmente andrà in crash.\n\n"
      u"Avviarlo comunque?",
      u"es una versión del juego distinta de la de esta build, y lo más probable es que se cierre.\n\n¿Iniciarlo "
      u"de todos modos?",
      u"adalah rilis game yang berbeda dari yang dipakai build ini, dan kemungkinan besar akan crash.\n\nTetap "
      u"jalankan?"}},
    {"YES", {u"Oui", u"Ja", u"Sì", u"Sí", u"Ya"}},
    {"NO", {u"Non", u"Nein", u"No", u"No", u"Tidak"}},
    {"The game failed to start, see the log in the logs folder.",
     {u"Le jeu n'a pas pu démarrer, voir le journal dans le dossier logs.",
      u"Das Spiel konnte nicht starten, siehe das Protokoll im Ordner logs.",
      u"Il gioco non è riuscito ad avviarsi, vedi il log nella cartella logs.",
      u"El juego no pudo iniciarse, consulta el registro en la carpeta logs.",
      u"Game gagal dimulai, lihat log di folder logs."}},
};

// Portuguese, kept apart from the rows above (the same phrases, in the same sentence case)
struct PortugueseEntry {
    std::string_view english;
    std::u16string_view text;
};
constexpr PortugueseEntry kPortuguese[] = {
    {"GENERAL", u"Geral"},
    {"DISPLAY", u"Tela"},
    {"GRAPHICS", u"Gráficos"},
    {"PRESS A KEY", u"Pressione uma tecla"},
    {"UNBOUND", u"Não atribuído"},
    {"TOUCH", u"Toque"},
    {"DRAG TO MOVE, PINCH OR - + TO RESIZE", u"Arraste para mover, faça pinça ou use - + para redimensionar"},
    {"EDITING RACE CONTROLS", u"Editando controles de corrida"},
    {"EDITING MENU CONTROLS", u"Editando controles de menu"},
    {"RACE", u"Corrida"},
    {"MENU", u"Menu"},
    {"PRESET", u"Predefinição"},
    {"CUSTOM", u"Personalizado"},
    {"MODERN (R2 GAS)", u"Moderno (R2 acelera)"},
    {"RESET TO DEFAULTS", u"Restaurar padrões"},
    {"EXIT GAME", u"Sair do jogo"},
    {"SHIFTING", u"Troca de marchas"},
    {"GEAR LEVER", u"Alavanca de câmbio"},
    {"VIBRATION", u"Vibração"},
    {"X / Y BUTTONS", u"Botões X / Y"},
    {"DRAG TACHOMETER", u"Conta-giros (drag)"},
    {"SPEEDOMETER", u"Velocímetro"},
    {"MINIMAP", u"Minimapa"},
    {"RACE INFO", u"Info da corrida"},
    {"QUALITY", u"Qualidade"},
    {"PERFORMANCE", u"Desempenho"},
    {"TOUCH CONTROLS", u"Controles por toque"},
    {"UPDATES", u"Atualizações"},
    {"CONTROLS", u"Controles"},
    {"RESOLUTION", u"Resolução"},
    {"RENDER RESOLUTION", u"Resolução de renderização"},
    {"VERTICAL SYNC", u"Sincronização vertical"},
    {"MAX FRAME RATE", u"Taxa de quadros máx."},
    {"FOG", u"Neblina"},
    {"RAIN", u"Chuva"},
    {"PARTICLES", u"Partículas"},
    {"ROAD REFLECTIONS", u"Reflexos da pista"},
    {"FULL", u"Total"},
    {"SHADER PRELOADING", u"Pré-carregamento de shaders"},
    {"CHEATS", u"Cheats"},
    {"MAX CASH", u"Dinheiro máx."},
    {"INFINITE NITROUS", u"Nitro infinito"},
    {"GHOST CARS", u"Carros fantasmas"},
    {"MAX DRIFT POINTS", u"Pontos de drift máx."},
    {"UNLOCK ALL", u"Desbloquear tudo"},
    {"AUTO SHIFT IN DRAG", u"Câmbio automático no drag"},
    {"MAX", u"Máx"},
    {"GLOW", u"Brilho"},
    {"MOTION BLUR", u"Desfoque de movimento"},
    {"ASPECT RATIO", u"Proporção da tela"},
    {"FULL SCREEN", u"Tela cheia"},
    {"SCREEN FILTER", u"Filtro de tela"},
    {"SHARPEN", u"Nitidez"},
    {"VIVID", u"Vívido"},
    {"FPS COUNTER POSITION", u"Posição do contador de FPS"},
    {"SHOW CPU / GPU USAGE", u"Mostrar uso de CPU / GPU"},
    {"SHOW TEMPERATURES", u"Mostrar temperaturas"},
    {"TOP CENTER", u"Superior central"},
    {"TOP LEFT", u"Superior esquerdo"},
    {"TOP RIGHT", u"Superior direito"},
    {"BOTTOM LEFT", u"Inferior esquerdo"},
    {"BOTTOM CENTER", u"Inferior central"},
    {"BOTTOM RIGHT", u"Inferior direito"},
    {"FPS COUNTER STYLE", u"Estilo do contador de FPS"},
    {"SIMPLE", u"Simples"},
    {"DETAILED", u"Detalhado"},
    {"FPS COUNTER", u"Contador de FPS"},
    {"ANISOTROPIC FILTERING", u"Filtragem anisotrópica"},
    {"LANGUAGE", u"Idioma"},
    {"AUDIO OUTPUT", u"Saída de áudio"},
    {"SELECT", u"Selecionar"},
    {"CONTRIBUTORS", u"Colaboradores"},
    {"LINUX AND CINEMATIC MODE", u"Linux e modo cinematográfico"},
    {"CONTROLLER SETTINGS", u"Configurações do controle"},
    {"LANDSCAPE ORIENTATION", u"Orientação paisagem"},
    {"RESTART", u"Reiniciar"},
    {"CONTROLS OPACITY", u"Opacidade dos controles"},
    {"STICK MODE", u"Modo do analógico"},
    {"FLOATING", u"Flutuante"},
    {"FIXED", u"Fixo"},
    {"CONTROLS SIZE", u"Tamanho dos controles"},
    {"EDIT CONTROLS POSITION", u"Editar posição dos controles"},
    {"STEERING", u"Direção"},
    {"ARROWS", u"Setas"},
    {"WHEEL", u"Volante"},
    {"TILT", u"Inclinar o celular"},
    {"TILT ANGLE", u"Ângulo de inclinação"},
    {"CREDITS", u"Créditos"},
    {"ANDROID PORT", u"Port para Android"},
    {"RECOMPILER AND RUNTIME", u"Recompilador e runtime"},
    {"LIBRARIES", u"Bibliotecas"},
    {"XBOX REFERENCES", u"Referências do Xbox"},
    {"SUPPORT", u"Apoie"},
    {"DONATE", u"Doar"},
    {"FULLSCREEN", u"Tela cheia"},
    {"WINDOWED", u"Em janela"},
    {"BORDERLESS", u"Janela sem bordas"},
    {"ON", u"Ligado"},
    {"OFF", u"Desligado"},
    {"UNLIMITED", u"Ilimitado"},
    {"REFRESH RATE", u"Taxa de atualização da tela"},
    {"AUTOMATIC", u"Automático"},
    {"GAME DEFAULT", u"Padrão do jogo"},
    {"NOT SUPPORTED", u"Não suportado"},
    {"MONO", u"Mono"},
    {"2.0 STEREO", u"2.0 Estéreo"},
    {"5.1 SURROUND", u"5.1 Surround"},
    {"(DEFAULT)", u"(padrão)"},
    {"(RESTART)", u"(reiniciar)"},
    {"ENGLISH", u"Inglês"},
    {"FRENCH", u"Francês"},
    {"GERMAN", u"Alemão"},
    {"ITALIAN", u"Italiano"},
    {"SPANISH", u"Espanhol"},
    {"INDONESIAN", u"Bahasa Indonesia"},
    {"DUTCH", u"Holandês"},
    {"SWEDISH", u"Sueco"},
    {"DANISH", u"Dinamarquês"},
    {"PORTUGUESE", u"Português"},
    {"OPEN", u"Abrir"},
    {"CHECK FOR UPDATES", u"Verificar atualizações"},
    {"CHECK", u"Verificar"},
    {"DEFAULT", u"Padrão"},
    {"SETTINGS PANEL", u"Painel de configurações"},
    {"BLACK", u"Botão preto"},
    {"WHITE", u"Botão branco"},
    {"LEFT TRIGGER", u"Gatilho esquerdo"},
    {"RIGHT TRIGGER", u"Gatilho direito"},
    {"DPAD UP", u"D-pad para cima"},
    {"DPAD DOWN", u"D-pad para baixo"},
    {"DPAD LEFT", u"D-pad para a esquerda"},
    {"DPAD RIGHT", u"D-pad para a direita"},
    {"LEFT THUMB", u"Clique do analógico esquerdo"},
    {"RIGHT THUMB", u"Clique do analógico direito"},
    {"LEFT STICK UP", u"Analógico esquerdo para cima"},
    {"LEFT STICK DOWN", u"Analógico esquerdo para baixo"},
    {"LEFT STICK LEFT", u"Analógico esquerdo para a esquerda"},
    {"LEFT STICK RIGHT", u"Analógico esquerdo para a direita"},
    {"RIGHT STICK UP", u"Analógico direito para cima"},
    {"RIGHT STICK DOWN", u"Analógico direito para baixo"},
    {"RIGHT STICK LEFT", u"Analógico direito para a esquerda"},
    {"RIGHT STICK RIGHT", u"Analógico direito para a direita"},
    {"PRESS", u"Pressione"},
    {"SETTINGS", u"Configurações"},
    {"BACK", u"Voltar"},
    {"DEFAULTS", u"Padrões"},
    {"MOUSE", u"Mouse"},
    {"KEYBOARD", u"Teclado"},
    {"Press a key or mouse button to bind, Escape cancels",
     u"Pressione uma tecla ou botão do mouse para atribuir, Esc cancela"},
    {"Right click or Delete clears the key", u"Clique direito ou Delete limpa a tecla"},
    {"CONTROLLER", u"Controle"},
    {"PRESS A BUTTON", u"Pressione um botão"},
    {"Press a button on the controller to bind, wait 5 seconds to cancel",
     u"Pressione um botão do controle para atribuir, aguarde 5 segundos para cancelar"},
    {"Right click or Delete restores the default", u"Clique direito ou Delete restaura o padrão"},
    {"RESET", u"Redefinir"},
    {"CANCEL", u"Cancelar"},
    {"HIDE", u"Ocultar"},
    {"SHOW", u"Mostrar"},
    {"DONE", u"Concluir"},
    {"is a different release of the game than this build was made from, and will most likely crash.\n\nStart it "
     "anyway?",
     u"é uma versão do jogo diferente da usada para fazer esta build, e muito provavelmente vai travar.\n\nIniciar "
     u"mesmo assim?"},
    {"YES", u"Sim"},
    {"NO", u"Não"},
    {"The game failed to start, see the log in the logs folder.",
     u"O jogo não conseguiu iniciar, veja o registro na pasta logs."},
};

bool Same(std::string_view a, std::string_view b) {
    auto upper = [](char c) { return char(std::toupper(uint8_t(c))); };
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [&](char x, char y) {
               return upper(x) == upper(y);
           });
}

bool WordChar(char c) { return std::isalnum(uint8_t(c)) != 0; }

constexpr int kPortugueseColumn = 5;

// the language the game booted in, -1 for English or one this disc cannot boot in
int Language() {
    static const int language = [] {
        if (!game::LanguageAvailable(game::BootLanguage())) return -1;
        auto at = std::find(std::begin(game::kLanguages), std::end(game::kLanguages), game::BootLanguage());
        if (at == std::end(game::kLanguages)) return -1;
        // the recomp's own text is in the first five after English, Portuguese in its own table (kPortuguese, column
        // kPortugueseColumn); Dutch, Swedish and Danish keep the panel's English
        if (game::BootLanguage() == "por") return kPortugueseColumn;
        int i = int(at - std::begin(game::kLanguages)) - 1;
        return i < int(std::size(kEntries[0].text)) ? i : -1;
    }();
    return language;
}

// null where the entry has none in this language, so the English shows
const char16_t* Translation(std::string_view english) {
    if (Language() == kPortugueseColumn) {
        for (const PortugueseEntry& e : kPortuguese)
            if (Same(e.english, english)) return e.text.data();
        return nullptr;
    }
    for (const Entry& e : kEntries)
        if (Same(e.english, english)) return e.text[Language()].empty() ? nullptr : e.text[Language()].data();
    return nullptr;
}

// the longest phrase with a translation from text[at], at a word start; end set past it
const char16_t* PhraseAt(std::string_view text, size_t at, size_t& end) {
    if (at && WordChar(text[at - 1])) return nullptr;
    for (end = text.size(); end > at; end--) {
        if (end < text.size() && WordChar(text[end])) continue;
        if (const char16_t* found = Translation(text.substr(at, end - at))) return found;
    }
    return nullptr;
}

// latin 1 lower case to upper; 0xF7 is the division sign
char16_t Upper(char16_t c) {
    bool lower = (c >= u'a' && c <= u'z') || (c >= 0xE0 && c <= 0xFE && c != 0xF7);
    return lower ? char16_t(c - 0x20) : c;
}

void AppendUtf8(std::string& out, char16_t c) {
    if (c < 0x80) {
        out += char(c);
    } else if (c < 0x800) {
        out += char(0xC0 | c >> 6);
        out += char(0x80 | (c & 0x3F));
    } else {
        out += char(0xE0 | c >> 12);
        out += char(0x80 | ((c >> 6) & 0x3F));
        out += char(0x80 | (c & 0x3F));
    }
}

}  // namespace

std::string app::Ui(std::string_view text, bool caps) {
    if (Language() < 0) return std::string(text);
    // the panel's thread and the game's
    static std::mutex lock;
    static std::map<std::string, std::string> cache;
    std::lock_guard guard(lock);
    std::string key = std::string(text) + (caps ? "\1" : "\2");
    if (auto it = cache.find(key); it != cache.end()) return it->second;
    std::string out;
    size_t i = 0;
    while (i < text.size()) {
        size_t end = 0;
        const char16_t* found = PhraseAt(text, i, end);
        if (!found) {
            out += text[i++];
            continue;
        }
        for (; *found; found++) AppendUtf8(out, caps ? Upper(*found) : *found);
        i = end;
    }
    return cache[key] = out;
}
