#ifndef NEXTUI_I18N_CATALOG_H
#define NEXTUI_I18N_CATALOG_H
#include <stddef.h>
#include <string.h>
/* Initial translations. Missing entries deliberately fall back to English. */
static inline const char *I18N_text(const char *en, const char *fr, int lang) {
    if (lang == 1) return fr;
    if (lang < 2 || lang > 7 || !en) return en;
    static const struct { const char *en; const char *text[6]; } catalog[] = {
        {"Appearance", {"Apariencia", "Aspetto", "Megjelenés", "Aparência", "Вигляд", "Darstellung"}},
        {"Display", {"Pantalla", "Schermo", "Kijelző", "Tela", "Екран", "Anzeige"}},
        {"System", {"Sistema", "Sistema", "Rendszer", "Sistema", "Система", "System"}},
        {"In-Game", {"En juego", "In gioco", "Játék közben", "No jogo", "У грі", "Im Spiel"}},
        {"Network", {"Red", "Rete", "Hálózat", "Rede", "Мережа", "Netzwerk"}},
        {"About", {"Acerca de", "Informazioni", "Névjegy", "Sobre", "Про програму", "Über"}},
        {"Assignments", {"Asignaciones", "Assegnazioni", "Hozzárendelések", "Atribuições", "Призначення", "Belegungen"}},
        {"FN switch", {"Interruptor FN", "Interruttore FN", "FN kapcsoló", "Interruptor FN", "Перемикач FN", "FN-Schalter"}},
        {"Main", {"Principal", "Principale", "Főmenü", "Principal", "Головне", "Hauptmenü"}},
        {"Font", {"Fuente", "Carattere", "Betűtípus", "Fonte", "Шрифт", "Schriftart"}},
        {"Font size", {"Tamaño de fuente", "Dimensione carattere", "Betűméret", "Tamanho da fonte", "Розмір шрифту", "Schriftgröße"}},
        {"Font style", {"Estilo de fuente", "Stile carattere", "Betűstílus", "Estilo da fonte", "Стиль шрифту", "Schriftstil"}},
        {"Brightness", {"Brillo", "Luminosità", "Fényerő", "Brilho", "Яскравість", "Helligkeit"}},
        {"Volume", {"Volumen", "Volume", "Hangerő", "Volume", "Гучність", "Lautstärke"}},
        {"Off", {"Desactivado", "Disattivato", "Ki", "Desligado", "Вимкнено", "Aus"}},
        {"On", {"Activado", "Attivato", "Be", "Ligado", "Увімкнено", "Ein"}},
        {"Default", {"Predeterminado", "Predefinito", "Alapértelmezett", "Padrão", "Типово", "Standard"}},
        {"Notifications", {"Notificaciones", "Notifiche", "Értesítések", "Notificações", "Сповіщення", "Benachrichtigungen"}},
        {"Recents", {"Recientes", "Recenti", "Legutóbbiak", "Recentes", "Нещодавні", "Zuletzt gespielt"}},
        {"Games", {"Juegos", "Giochi", "Játékok", "Jogos", "Ігри", "Spiele"}},
        {"Tools", {"Herramientas", "Strumenti", "Eszközök", "Ferramentas", "Інструменти", "Werkzeuge"}},
        {"Collections", {"Colecciones", "Collezioni", "Gyűjtemények", "Coleções", "Колекції", "Sammlungen"}},
        {"Sleep", {"Suspender", "Sospendi", "Alvás", "Suspender", "Сон", "Schlafen"}},
        {"Reboot", {"Reiniciar", "Riavvia", "Újraindítás", "Reiniciar", "Перезапустити", "Neustart"}},
        {"Poweroff", {"Apagar", "Spegni", "Kikapcsolás", "Desligar", "Вимкнути", "Ausschalten"}},
        {"No Preview", {"Sin vista previa", "Nessuna anteprima", "Nincs előnézet", "Sem prévia", "Немає перегляду", "Keine Vorschau"}},
        {"Empty folder", {"Carpeta vacía", "Cartella vuota", "Üres mappa", "Pasta vazia", "Порожня тека", "Ordner leer"}},
        {"Quick resume on power off", {"Reanudación rápida al apagar", "Ripresa rapida allo spegnimento", "Gyors folytatás kikapcsolás után", "Retomada rápida ao desligar", "Швидке відновлення після вимкнення", "Schnellfortsetzung nach Ausschalten"}},
        {"Auto save and load", {"Guardar y cargar automáticamente", "Salvataggio e caricamento automatici", "Automatikus mentés és betöltés", "Salvar e carregar automaticamente", "Автозбереження і завантаження", "Automatisch speichern und laden"}},
        {"Reset to defaults", {"Restablecer valores", "Ripristina predefiniti", "Alapértékek visszaállítása", "Restaurar padrões", "Відновити типові", "Standard wiederherstellen"}},
        {"Time spent having fun: %s", {"Tiempo de juego: %s", "Tempo di gioco: %s", "Játékidő: %s", "Tempo de jogo: %s", "Час гри: %s", "Spielzeit: %s"}},
        {"  AVERAGE ", {"  PROMEDIO ", "  MEDIA ", "  ÁTLAG ", "  MÉDIA ", "  СЕРЕДНЄ ", "  DURCHSCHNITT "}},
        {"  # PLAYS ", {"  PARTIDAS ", "  PARTITE ", "  JÁTÉKOK ", "  PARTIDAS ", "  ІГОР ", "  SPIELE "}},
        {"12 HOUR", {"12 HORAS", "12 ORE", "12 ÓRA", "12 HORAS", "12 ГОДИН", "12 STUNDEN"}},
        {"24 HOUR", {"24 HORAS", "24 ORE", "24 ÓRA", "24 HORAS", "24 ГОДИНИ", "24 STUNDEN"}},
        {"Since Charge: %s", {"Desde la carga: %s", "Dalla carica: %s", "Töltés óta: %s", "Desde a carga: %s", "Після заряджання: %s", "Seit Ladung: %s"}},
        {"Current: %s", {"Actual: %s", "Attuale: %s", "Jelenlegi: %s", "Atual: %s", "Поточний: %s", "Aktuell: %s"}},
        {"Remaining: %s", {"Restante: %s", "Rimanente: %s", "Hátralévő: %s", "Restante: %s", "Залишилось: %s", "Verbleibend: %s"}},
        {"Longest: %s", {"Máximo: %s", "Massimo: %s", "Leghosszabb: %s", "Mais longo: %s", "Найдовше: %s", "Längste: %s"}},
        {"calculating", {"calculando", "calcolo", "számítás", "calculando", "обчислення", "berechne"}},
        {"Battery usage: Last %s", {"Batería: últimas %s", "Batteria: ultime %s", "Akkumulátor: utolsó %s", "Bateria: últimas %s", "Батарея: останні %s", "Akku: letzte %s"}},
        {"BACK", {"VOLVER", "INDIETRO", "VISSZA", "VOLTAR", "НАЗАД", "ZURÜCK"}},
        {"OPEN", {"ABRIR", "APRI", "MEGNYITÁS", "ABRIR", "ВІДКРИТИ", "ÖFFNEN"}},
        {"OKAY", {"ACEPTAR", "OK", "OK", "OK", "ГАРАЗД", "OK"}},
        {"CANCEL", {"CANCELAR", "ANNULLA", "MÉGSE", "CANCELAR", "СКАСУВАТИ", "ABBRECHEN"}},
        {"SET", {"AJUSTAR", "IMPOSTA", "BEÁLLÍTÁS", "DEFINIR", "ЗАДАТИ", "EINSTELLEN"}},
        {"SCROLL", {"DESPLAZAR", "SCORRI", "GÖRGETÉS", "ROLAR", "ГОРТАТИ", "SCROLLEN"}},
        {"RESUME", {"CONTINUAR", "RIPRENDI", "FOLYTATÁS", "RETOMAR", "ПРОДОВЖИТИ", "FORTSETZEN"}},
        {"REMOVE", {"QUITAR", "RIMUOVI", "ELTÁVOLÍTÁS", "REMOVER", "ВИДАЛИТИ", "ENTFERNEN"}},
        {"SLEEP", {"SUSPENDER", "SOSPENDI", "ALVÁS", "SUSPENDER", "СОН", "SCHLAFEN"}},
        {"SAVE", {"GUARDAR", "SALVA", "MENTÉS", "SALVAR", "ЗБЕРЕГТИ", "SPEICHERN"}},
        {"LOAD", {"CARGAR", "CARICA", "BETÖLTÉS", "CARREGAR", "ЗАВАНТАЖИТИ", "LADEN"}},
        {"EXIT", {"SALIR", "ESCI", "KILÉPÉS", "SAIR", "ВИХІД", "BEENDEN"}},
        {"SELECT", {"ELEGIR", "SELEZIONA", "KIVÁLASZTÁS", "SELECIONAR", "ОБРАТИ", "AUSWÄHLEN"}},
    };
    for (size_t i = 0; i < sizeof(catalog) / sizeof(catalog[0]); ++i)
        if (!strcmp(en, catalog[i].en)) return catalog[i].text[lang - 2];
    return en;
}
#endif
