// CarryAll in other languages: the page in VISE Menu and STOW in the weapon wheel.
// Included by CarryAll.cpp inside its namespace, after the settings.
//
// tr("English text") gives the text in the player's language. The English text must match the
// code exactly. A phrase without a line here stays English. Log lines are always English.
//
// To add a language: one more text in every line below, then Language and parse_language() in
// CarryAll.cpp, the list in settings_menu.h and the places in wheel_hint.h.
//
// VISE Menu's limits, where an accented letter counts as two: a label 80, a help text 240,
// the "Settings" line 120. Two rows must never have the same label.
#pragma once

struct Phrase { const char* english; const char* spanish; const char* french; };
constexpr Phrase PHRASES[]{
    // Weapon wheel. Plain letters only: the wheel code does not handle accents.
    {"STOW", "GUARDAR", "RANGER"},
    {"BAG", "BOLSA", "SAC"},

    // The page and its first line
    {"Hide your rifle in your bag. Buttons and options, saved as you change them.",
     "Oculta tu arma larga en la bolsa. Los cambios en los botones y las opciones se guardan automáticamente.",
     "Cachez votre fusil dans votre sac. Boutons et options, enregistrés dès que vous les changez."},
    {"Settings", "Ajustes", "Réglages"},
    {"Changes are saved for you",
     "Los cambios se guardan automáticamente",
     "Les changements sont enregistrés automatiquement"},
    {"Close this menu once to change its language",
     "Cierra este menú para aplicar el cambio de idioma",
     "Fermez ce menu une fois pour changer sa langue"},
    {"Everything is back to default",
     "Todos los ajustes vuelven a sus valores predeterminados",
     "Tout est revenu aux valeurs par défaut"},
    {"Reset, but not the keyboard: another CarryAll shortcut uses the default key",
     "Ajustes restablecidos, salvo el teclado: otro atajo de CarryAll ya utiliza la tecla predeterminada",
     "Réinitialisé, sauf le clavier : un autre raccourci CarryAll utilise la touche par défaut"},
    {"Could not save CarryAll.ini. Changes last until you close the game",
     "No se pudo guardar CarryAll.ini. Los cambios solo se mantendrán hasta que cierres el juego",
     "Impossible d'enregistrer CarryAll.ini. Les changements durent jusqu'à la fermeture du jeu"},
    {"Not used yet: ", "Aún no se aplica: ", "Pas encore appliqué : "},
    {"this value is not possible", "este valor no es válido", "cette valeur n'est pas possible"},
    {"choose two different keys", "elige dos teclas distintas", "choisissez deux touches différentes"},
    {"choose two different buttons", "elige dos botones distintos", "choisissez deux boutons différents"},
    {"another CarryAll shortcut uses this key",
     "otro atajo de CarryAll ya utiliza esta tecla",
     "un autre raccourci CarryAll utilise cette touche"},
    {"check the buttons", "revisa los botones", "vérifiez les boutons"},

    // Language
    {"The language of this page and of STOW in the weapon wheel. Automatic: the language of the game.",
     "El idioma de esta página y de GUARDAR en la rueda de armas. Automático: el idioma del juego.",
     "La langue de cette page et de RANGER dans la roue des armes. Automatique : la langue du jeu."},

    // Hiding a gun
    {"HIDING A GUN", "OCULTAR UN ARMA", "CACHER UNE ARME"},
    {"Parachute counts as a bag", "El paracaídas cuenta como bolsa", "Le parachute compte comme un sac"},
    {"A parachute that is visible on your back can hide a gun too.",
     "Un paracaídas que lleves a la vista en la espalda también permite ocultar un arma.",
     "Un parachute visible sur votre dos peut aussi cacher une arme."},
    {"Sling without a bag", "Llevar el arma a la espalda sin bolsa", "Porter l'arme sans sac"},
    {"No bag? The button puts the gun on your back in plain sight.",
     "¿No tienes bolsa? El botón te permite llevar el arma colgada a la espalda, a la vista.",
     "Pas de sac ? Le bouton met l'arme sur votre dos, à la vue de tous."},
    {"Long guns per bag", "Cantidad de armas largas por bolsa", "Armes longues par sac"},
    {"In a duffel. A backpack or a parachute always holds one.",
     "En una bolsa de deporte. La mochila y el paracaídas solo permiten guardar un arma.",
     "Dans un sac de sport. Un sac à dos ou un parachute n'en contient jamais plus d'une."},
    {"Stow from the weapon wheel", "Guardar desde la rueda de armas", "Ranger depuis la roue des armes"},
    {"In the open wheel, highlight a long gun, press STOW (your CarryAll button), then close the wheel on that gun.",
     "Con la rueda abierta, selecciona un arma larga, pulsa GUARDAR (tu botón de CarryAll) y cierra la rueda con esa arma seleccionada.",
     "Roue ouverte, pointez une arme longue, appuyez sur RANGER (votre bouton CarryAll), puis fermez la roue sur cette arme."},
    {"Keep hidden in vehicles", "Mantener el arma oculta en los vehículos", "Garder cachée en véhicule"},
    {"The gun stays hidden when you get in, drive and get out.",
     "El arma permanece oculta al subir al vehículo, conducir y bajar de él.",
     "L'arme reste cachée quand vous montez, conduisez et descendez."},
    {"Empty duffel in your trunk", "Bolsa de deporte vacía en el maletero", "Sac vide dans le coffre"},
    {"Always: one waits in the trunk. With the button: press it behind your car. Off: never.",
     "Siempre: hay una bolsa vacía en el maletero. Con el botón: pulsa el botón detrás de tu coche para que aparezca una. Desactivado: la bolsa nunca aparece.",
     "Toujours : un sac attend dans le coffre. Avec le bouton : appuyez derrière votre voiture. Non : jamais."},
    {"Always", "Siempre", "Toujours"},
    {"With the button", "Con el botón", "Avec le bouton"},
    {"Off", "Desactivado", "Non"},
    {"Empty duffel design", "Diseño de la bolsa de deporte vacía", "Modèle du sac vide"},
    {"Which design the empty duffel gets. Less Pink: mostly plain bags. Specific: pick it in the next row.",
     "El diseño de la bolsa de deporte vacía. Menos rosa: casi siempre bolsas lisas. Específico: elígelo en la fila siguiente.",
     "Le modèle du sac vide. Moins de rose : surtout des sacs unis. Précis : choisissez-le à la ligne suivante."},
    {"Random", "Aleatorio", "Au hasard"},
    {"Random (Less Pink)", "Aleatorio (menos rosa)", "Au hasard (moins de rose)"},
    {"Specific", "Específico", "Précis"},
    {"Specific duffel", "Bolsa de deporte específica", "Sac précis"},
    {"If one already waits in your trunk, walk away and come back without a bag to change it.",
     "Si ya hay una en el maletero, aléjate y vuelve sin bolsa para que cambie.",
     "Si un sac attend déjà dans le coffre, éloignez-vous et revenez sans sac pour le changer."},
    {"Black", "Negra", "Noir"},
    {"Gray", "Gris", "Gris"},
    {"Brown", "Marrón", "Marron"},
    {"Light gray", "Gris claro", "Gris clair"},
    {"Green", "Verde", "Vert"},
    {"Burgundy", "Burdeos", "Bordeaux"},
    {"Blue and red", "Azul y roja", "Bleu et rouge"},
    {"Red and black", "Roja y negra", "Rouge et noir"},
    {"Brown pattern", "Marrón estampada", "Marron à motif"},
    {"Light green camo", "Camuflaje verde claro", "Camouflage vert clair"},
    {"Swinger Club (blue)", "Swinger Club (azul)", "Swinger Club (bleu)"},
    {"Red and green floral", "Flores rojas y verdes", "Fleurs rouges et vertes"},
    {"Pink", "Rosa", "Rose"},
    {"Pink cheetah", "Guepardo rosa", "Guépard rose"},
    {"Eris (pink and red)", "Eris (rosa y roja)", "Eris (rose et rouge)"},
    {"Animate hiding", "Animación al guardar", "Animation de rangement"},
    {"On: put the gun away with an animation. Off: instantly.",
     "Activado: guarda el arma con una animación. Desactivado: se guarda al instante.",
     "Oui : ranger l'arme avec une animation. Non : instantanément."},

    // Drawing a gun
    {"DRAWING A GUN", "SACAR UN ARMA", "SORTIR UNE ARME"},
    {"Taking out a hidden gun", "Al sacar un arma oculta", "Sortir une arme cachée"},
    {"Draw it into your hands, or only make it visible on your back.",
     "Puedes empuñarla o hacer que solo aparezca en tu espalda.",
     "La prendre en main, ou seulement la rendre visible sur votre dos."},
    {"Into your hands", "En las manos", "Dans les mains"},
    {"Onto your back", "A la espalda", "Sur le dos"},
    {"Draw with empty hands", "Sacar con las manos vacías", "Sortir une arme à mains vides"},
    {"With nothing hidden, the button draws a gun you carry that suits the situation.",
     "Si no tienes ninguna arma oculta, el botón saca una de las armas que llevas, según cuál sea más adecuada para la situación.",
     "Si rien n'est caché, le bouton sort une arme que vous portez, selon la situation."},
    {"Animate drawing", "Animación al sacar", "Animation de sortie"},
    {"On: draw the gun with an animation. Off: instantly.",
     "Activado: saca el arma con una animación. Desactivado: se saca al instante.",
     "Oui : sortir l'arme avec une animation. Non : instantanément."},

    // Keyboard
    {"KEYBOARD", "TECLADO", "CLAVIER"},
    {"Use the keyboard", "Usar el teclado", "Utiliser le clavier"},
    {"Turn the CarryAll key on or off.",
     "Activa o desactiva la tecla de CarryAll.",
     "Active ou désactive la touche CarryAll."},
    {"Key press type", "Tipo de pulsación", "Type d'appui sur la touche"},
    {"How you press the key to hide or draw.",
     "Define cómo debes pulsar la tecla para ocultar o sacar el arma.",
     "Comment appuyer sur la touche pour cacher ou sortir l'arme."},
    {"Single press", "Una pulsación", "Appui simple"},
    {"Double tap", "Doble pulsación", "Double appui"},
    {"Hold", "Mantener pulsado", "Maintenir"},
    {"Two buttons together", "Dos a la vez", "Deux boutons ensemble"},
    {"Key", "Tecla", "Touche"},
    {"Hides, slings or draws the gun. F4, F6, F10, F11 and Insert are often used by VISE Menu or other mods.",
     "Oculta, lleva colgada o saca el arma. VISE Menu y otros mods suelen usar F4, F6, F10, F11 e Insert.",
     "Cache, porte ou sort l'arme. F4, F6, F10, F11 et Insert sont souvent utilisées par VISE Menu ou d'autres mods."},
    {"Second key", "Segunda tecla", "Deuxième touche"},
    {"Hold both keys at the same time.",
     "Mantén pulsadas ambas teclas.",
     "Maintenez les deux touches en même temps."},
    {"Key hold time (ms)",
     "Tiempo que debes mantener pulsada la tecla (ms)",
     "Durée de maintien, touche (ms)"},
    {"How long to hold the key. 1000 is one second.",
     "Tiempo que debes mantener pulsada la tecla. 1000 ms equivalen a un segundo.",
     "Combien de temps maintenir la touche. 1000 = une seconde."},
    {"Key double tap time (ms)",
     "Tiempo máximo entre pulsaciones, tecla (ms)",
     "Délai du double appui, touche (ms)"},
    {"Longest pause between the two taps.",
     "Tiempo máximo entre ambas pulsaciones.",
     "Pause maximale entre les deux appuis."},
    {"Right mouse", "Botón derecho del ratón", "Clic droit"},
    {"Space", "Espacio", "Espace"},
    {"Home", "Inicio", "Début"},
    {"End", "Fin", "Fin"},
    {"PageUp", "RePág", "Page préc."},
    {"PageDown", "AvPág", "Page suiv."},
    {"Delete", "Supr", "Suppr"},
    {"Up", "Arriba", "Haut"},
    {"Down", "Abajo", "Bas"},
    {"Left", "Izquierda", "Gauche"},
    {"Right", "Derecha", "Droite"},
    {" (from the INI)", " (del INI)", " (du fichier INI)"},

    // Controller
    {"CONTROLLER", "MANDO", "MANETTE"},
    {"Use the controller", "Usar el mando", "Utiliser la manette"},
    {"Turn the CarryAll controller button on or off.",
     "Activa o desactiva el botón de CarryAll en el mando.",
     "Active ou désactive le bouton CarryAll de la manette."},
    {"Button press type", "Tipo de pulsación del botón", "Type d'appui sur le bouton"},
    {"How you press the button to hide or draw.",
     "Define cómo debes pulsar el botón para ocultar o sacar el arma.",
     "Comment appuyer sur le bouton pour cacher ou sortir l'arme."},
    {"Button", "Botón", "Bouton"},
    {"Hides, slings or draws the gun. PlayStation: LT is L2, LB is L1, A is Cross, B is Circle, X is Square, Y is Triangle.",
     "Oculta, lleva colgada o saca el arma. En PlayStation: LT equivale a L2; LB, a L1; A, a la Cruz; B, al Círculo; X, al Cuadrado; e Y, al Triángulo.",
     "Cache, porte ou sort l'arme. PlayStation : LT = L2, LB = L1, A = Croix, B = Rond, X = Carré, Y = Triangle."},
    {"View (Back)", "Vista (Atrás)", "Affichage (Back)"},
    {"Menu (Start)", "Menú (Inicio)", "Menu (Start)"},
    {"D-pad Up", "Cruceta arriba", "Croix haut"},
    {"D-pad Down", "Cruceta abajo", "Croix bas"},
    {"D-pad Left", "Cruceta izquierda", "Croix gauche"},
    {"D-pad Right", "Cruceta derecha", "Croix droite"},
    {"Second button", "Segundo botón", "Deuxième bouton"},
    {"Hold both buttons at the same time.",
     "Mantén pulsados ambos botones.",
     "Maintenez les deux boutons en même temps."},
    {"Button hold time (ms)",
     "Tiempo que debes mantener pulsado el botón (ms)",
     "Durée de maintien, bouton (ms)"},
    {"How long to hold the button. 1000 is one second.",
     "Tiempo que debes mantener pulsado el botón. 1000 ms equivalen a un segundo.",
     "Combien de temps maintenir le bouton. 1000 = une seconde."},
    {"Button double tap time (ms)",
     "Tiempo máximo entre pulsaciones, botón (ms)",
     "Délai du double appui, bouton (ms)"},
    {"STOW button style", "Estilo de los iconos de GUARDAR", "Style du bouton RANGER"},
    {"The buttons that STOW shows in the weapon wheel. Automatic: PlayStation while a DualSense or DualShock 4 is connected.",
     "Los iconos que GUARDAR muestra en la rueda de armas. En Automático, se muestran los de PlayStation cuando hay un DualSense o DualShock 4 conectado.",
     "Les boutons que RANGER affiche dans la roue des armes. Automatique : PlayStation si une DualSense ou DualShock 4 est connectée."},
    {"Automatic", "Automático", "Automatique"},

    // Advanced
    {"ADVANCED", "AVANZADO", "AVANCÉ"},
    {"Check hidden gun every (ms)",
     "Intervalo de comprobación del arma oculta (ms)",
     "Vérifier l'arme cachée toutes les (ms)"},
    {"Default 250. Lower notices a dropped bag sooner. Only used with Keep hidden in vehicles off.",
     "Predeterminado: 250. Con un valor más bajo, CarryAll detecta antes si se te cae la bolsa. Solo se usa cuando «Mantener el arma oculta en los vehículos» está desactivado.",
     "Par défaut 250. Moins : un sac lâché est remarqué plus tôt. Utilisé seulement si Garder cachée en véhicule est sur Non."},
    {"Wait for animations (ms)", "Tiempo de espera de las animaciones (ms)", "Attente des animations (ms)"},
    {"Default 4000. How long CarryAll waits for the gun to be put away or drawn.",
     "Predeterminado: 4000. Tiempo que CarryAll espera a que el arma termine de guardarse o sacarse.",
     "Par défaut 4000. Combien de temps CarryAll attend que l'arme soit rangée ou sortie."},
    {"Wait after a vehicle (ms)",
     "Tiempo de espera tras salir de un vehículo (ms)",
     "Attente après un véhicule (ms)"},
    {"Default 5000. How long CarryAll waits for your bag to return to your back.",
     "Predeterminado: 5000. Tiempo que CarryAll espera a que la bolsa vuelva a tu espalda.",
     "Par défaut 5000. Combien de temps CarryAll attend que votre sac revienne sur votre dos."},

    // Reset
    {"RESET", "RESTABLECER", "RÉINITIALISER"},
    {"Reset to default", "Restablecer los valores predeterminados", "Revenir aux valeurs par défaut"},
    {"Puts every setting on this page back to its default, except the language. Press twice to confirm.",
     "Restablece todos los ajustes de esta página a sus valores predeterminados, excepto el idioma. Pulsa dos veces para confirmar.",
     "Remet tous les réglages de cette page à leur valeur par défaut, sauf la langue. Appuyez deux fois pour confirmer."},
    {"Press again to reset everything",
     "Pulsa de nuevo para restablecer todos los ajustes",
     "Appuyez encore pour tout réinitialiser"},
};

// Which language the game is in. The game has no working "which language" call (GET_CURRENT_LANGUAGE
// gave no answer on VISE 1.2.2), so CarryAll reads two of the game's own words and recognizes them.
enum class GameLanguage { Unknown, English, Spanish, French, Other };
std::atomic<GameLanguage> game_language{GameLanguage::Unknown};
constexpr uint64_t GET_LABEL = 0x5649534554584C47ull; // VISE::_GET_TEXT_LABEL, from the SDK's vise_builtins.hpp

// The game keeps its texts under a number that is made from the label's name in small letters.
constexpr uint32_t label_hash(std::string_view name) {
    uint32_t h = 0;
    for (const char c : name) { h += static_cast<unsigned char>(c); h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; h += h << 15;
    return h;
}
// The game's own word for a label, in small letters. Empty if the label or the call is not there.
std::string game_word(std::string_view label) {
    char text[64]{};
    vise_native_ctx_v1 call{};
    if (!invoke_hash(GET_LABEL, {label_hash(label), ptr(text), sizeof(text)}, call) || call.return_count < 1) return {};
    text[sizeof(text) - 1] = 0;
    std::string word = text;
    for (char& c : word) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + ('a' - 'A'));
    return word;
}
// The words of the prompts "Greet" and "Open". Spain and Latin America both count as Spanish.
// "abrir" alone proves nothing: it is also Portuguese.
GameLanguage recognize(const std::string& greet, const std::string& open) {
    if (greet.empty() && open.empty()) return GameLanguage::Unknown;
    const auto has = [&](const char* part) { return greet.find(part) != std::string::npos; };
    if (has("salud")) return GameLanguage::Spanish;
    if (has("salue") || has("bonjour") || open == "ouvrir") return GameLanguage::French;
    if (has("greet") || open == "open") return GameLanguage::English;
    return GameLanguage::Other;
}
// Asks again each time, in case the player changed it while playing. Only from the gameplay tick.
void read_game_language() {
    const std::string greet = game_word("interact_greet"), open = game_word("interact_open");
    const GameLanguage now = recognize(greet, open);
    static std::string told{"-"};
    if (greet + "/" + open != told) {
        told = greet + "/" + open;
        constexpr const char* NAMES[]{"not known", "English", "Spanish", "French", "another one"};
        log(("[CarryAll] The game's language: " + std::string(NAMES[static_cast<int>(now)]) + ", its words: \"" + told + "\"").c_str());
    }
    if (now != GameLanguage::Unknown) game_language = now; // else keep what is known
}
// The language CarryAll uses now: the player's choice, or with Auto the game's. Never Auto.
Language spoken() {
    if (settings.language != Language::Auto) return settings.language;
    const GameLanguage game = game_language;
    return game == GameLanguage::French ? Language::French : game == GameLanguage::Spanish ? Language::Spanish : Language::English;
}

const char* tr(const char* english, Language language) {
    if (language != Language::English)
        for (const Phrase& phrase : PHRASES)
            if (std::strcmp(phrase.english, english) == 0) return language == Language::Spanish ? phrase.spanish : phrase.french;
    return english;
}
const char* tr(const char* english) { return tr(english, spoken()); }
