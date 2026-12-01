// (round 394, TASKLIST A5, the owner: seed controls "explained, split apart, diagnosed, analysed, and understood")
// each key a seed line can have: what it is, in the five languages, and the original game's value where it has one
// (shown red when the line's differs), so a player can see a line key by key (the earth editor's Files, This seed explained).
#pragma once

namespace wow::seedkeys
{
    struct Key { const char* key; const char* original; const char* text[5]; };
    inline constexpr Key Keys[] = {
        { "v", nullptr, { "The seed line's layout (3 for a made earth).", "La forme de la ligne de graine (3 pour une terre créée).", "Aufbau der Startwertzeile (3 für eine gemachte Erde).", "La forma della riga del seme (3 per una terra creata).", "La forma de la línea de semilla (3 para una tierra creada)." } },
        { "seed", nullptr, { "The number every draw starts from: the same seed, the same game.", "Le nombre d'où part chaque tirage : même graine, même partie.", "Die Zahl, von der jeder Zug ausgeht: gleicher Startwert, gleiches Spiel.", "Il numero da cui parte ogni estrazione: stesso seme, stessa partita.", "El número del que parte cada sorteo: misma semilla, misma partida." } },
        { "kind", nullptr, { "A battle, a war map, or a made earth (multiverse).", "Une bataille, une carte de guerre ou une terre créée (multivers).", "Eine Schlacht, eine Kriegskarte oder eine gemachte Erde (Multiversum).", "Una battaglia, una mappa di guerra o una terra creata (multiverso).", "Una batalla, un mapa de guerra o una tierra creada (multiverso)." } },
        { "faction", nullptr, { "Your side: 0 the Humans, 1 the Martians, -1 drawn.", "Votre camp : 0 les Humains, 1 les Martiens, -1 tiré au sort.", "Ihre Seite: 0 Menschen, 1 Marsianer, -1 ausgelost.", "Il tuo schieramento: 0 Umani, 1 Marziani, -1 estratto.", "Tu bando: 0 humanos, 1 marcianos, -1 al azar." } },
        { "civil", nullptr, { "1: the other side is your faction too (a civil war).", "1 : l'autre camp est aussi votre faction (guerre civile).", "1: Die andere Seite ist auch Ihre Fraktion (Bürgerkrieg).", "1: l'altro schieramento è la tua stessa fazione (guerra civile).", "1: el otro bando es tu misma facción (guerra civil)." } },
        { "defends", nullptr, { "A battle: 1 you hold the base, 0 you attack it.", "Bataille : 1 vous tenez la base, 0 vous l'attaquez.", "Schlacht: 1 Sie halten die Basis, 0 Sie greifen an.", "Battaglia: 1 tieni la base, 0 la attacchi.", "Batalla: 1 defiendes la base, 0 la atacas." } },
        { "sector", nullptr, { "A battle: its sector, 1-30.", "Bataille : son secteur, 1-30.", "Schlacht: ihr Sektor, 1-30.", "Battaglia: il suo settore, 1-30.", "Batalla: su sector, 1-30." } },
        { "from", nullptr, { "A battle: the neighbour the attackers come from.", "Bataille : le voisin d'où viennent les attaquants.", "Schlacht: der Nachbar, aus dem die Angreifer kommen.", "Battaglia: il vicino da cui arrivano gli attaccanti.", "Batalla: el vecino del que llegan los atacantes." } },
        { "hour", nullptr, { "The hour, 0-23 (-1 drawn).", "L'heure, 0-23 (-1 tirée au sort).", "Die Stunde, 0-23 (-1 ausgelost).", "L'ora, 0-23 (-1 estratta).", "La hora, 0-23 (-1 al azar)." } },
        { "size", nullptr, { "The forces: 0 small, 1 medium, 2 large.", "Les forces : 0 petites, 1 moyennes, 2 grandes.", "Die Streitkräfte: 0 klein, 1 mittel, 2 groß.", "Le forze: 0 piccole, 1 medie, 2 grandi.", "Las fuerzas: 0 pequeñas, 1 medianas, 2 grandes." } },
        { "base", nullptr, { "A battle: 0 an outpost, 1 a base, 2 a fortress.", "Bataille : 0 avant-poste, 1 base, 2 forteresse.", "Schlacht: 0 Vorposten, 1 Basis, 2 Festung.", "Battaglia: 0 avamposto, 1 base, 2 fortezza.", "Batalla: 0 puesto, 1 base, 2 fortaleza." } },
        { "gen", nullptr, { "Each side's weapons, 1-3 (yours first).", "Les armes de chaque camp, 1-3 (les vôtres d'abord).", "Die Waffen jeder Seite, 1-3 (Ihre zuerst).", "Le armi di ogni schieramento, 1-3 (le tue prima).", "Las armas de cada bando, 1-3 (las tuyas primero)." } },
        { "per", "0", { "Units to a group: 0 the type's own, else 1-256 (past 8 the original would crash).", "Unités par groupe : 0 celles du type, sinon 1-256 (au-delà de 8 l'original plante).", "Einheiten je Gruppe: 0 die des Typs, sonst 1-256 (über 8 stürzt das Original ab).", "Unità per gruppo: 0 quelle del tipo, altrimenti 1-256 (oltre 8 l'originale si blocca).", "Unidades por grupo: 0 las del tipo, si no 1-256 (más de 8 el original falla)." } },
        { "balance", nullptr, { "A war map: 0 even, 1 you ahead, 2 behind, 3 a foothold.", "Carte : 0 égal, 1 vous en avance, 2 en retard, 3 une tête de pont.", "Kriegskarte: 0 ausgeglichen, 1 vorn, 2 hinten, 3 ein Brückenkopf.", "Mappa: 0 pari, 1 in vantaggio, 2 in svantaggio, 3 una testa di ponte.", "Mapa: 0 igualado, 1 por delante, 2 por detrás, 3 una cabeza de puente." } },
        { "attack", nullptr, { "A battle: the attackers' budget, percent of the size's (25-1000).", "Bataille : le budget des attaquants, en % de la taille (25-1000).", "Schlacht: Budget der Angreifer in % der Größe (25-1000).", "Battaglia: il budget degli attaccanti, % della taglia (25-1000).", "Batalla: el presupuesto atacante, % del tamaño (25-1000)." } },
        { "garrison", nullptr, { "A battle: the defenders, percent of the size's budget (0-1000).", "Bataille : les défenseurs, en % du budget (0-1000).", "Schlacht: die Verteidiger in % des Budgets (0-1000).", "Battaglia: i difensori, % del budget (0-1000).", "Batalla: los defensores, % del presupuesto (0-1000)." } },
        { "sectors", "0", { "A made earth's sectors, 2-30 (0 the original's British Isles).", "Secteurs d'une terre créée, 2-30 (0 les îles Britanniques).", "Sektoren einer gemachten Erde, 2-30 (0 die Britischen Inseln).", "Settori di una terra creata, 2-30 (0 le isole britanniche).", "Sectores de una tierra creada, 2-30 (0 las islas británicas)." } },
        { "width", "1498", { "The earth's width, 600-4096 (the original's 1498).", "Largeur de la terre, 600-4096 (l'original : 1498).", "Breite der Erde, 600-4096 (das Original: 1498).", "Larghezza della terra, 600-4096 (l'originale: 1498).", "Ancho de la tierra, 600-4096 (el original: 1498)." } },
        { "height", "2544", { "The earth's height, 600-4096 (the original's 2544).", "Hauteur de la terre, 600-4096 (l'original : 2544).", "Höhe der Erde, 600-4096 (das Original: 2544).", "Altezza della terra, 600-4096 (l'originale: 2544).", "Alto de la tierra, 600-4096 (el original: 2544)." } },
        { "land", nullptr, { "Percent of the earth that is land, 10-80.", "Part de terres, en %, 10-80.", "Landanteil in %, 10-80.", "Percentuale di terre, 10-80.", "Porcentaje de tierra, 10-80." } },
        { "islands", nullptr, { "0 one land mass; up to 100, many islands.", "0 une seule terre ; jusqu'à 100, beaucoup d'îles.", "0 eine Landmasse; bis 100 viele Inseln.", "0 una sola terra; fino a 100, molte isole.", "0 una sola tierra; hasta 100, muchas islas." } },
        { "rough", nullptr, { "The coasts' and borders' roughness, 0-100.", "Rugosité des côtes et frontières, 0-100.", "Rauheit der Küsten und Grenzen, 0-100.", "Asperità di coste e confini, 0-100.", "Aspereza de costas y fronteras, 0-100." } },
        { "lands", "0", { "Battle maps: 0 the original's, 1 made from the seed.", "Cartes de bataille : 0 celles de l'original, 1 créées.", "Schlachtkarten: 0 die des Originals, 1 gemacht.", "Mappe di battaglia: 0 originali, 1 create.", "Mapas de batalla: 0 los originales, 1 creados." } },
        { "moves", nullptr, { "Sectors moved by hand: point:x:y.", "Secteurs déplacés à la main : point:x:y.", "Von Hand verschobene Sektoren: Punkt:x:y.", "Settori spostati a mano: punto:x:y.", "Sectores movidos a mano: punto:x:y." } },
        { "cut", nullptr, { "Sectors cut, their land to their neighbours.", "Secteurs supprimés, leurs terres aux voisins.", "Entfernte Sektoren, ihr Land an die Nachbarn.", "Settori tolti, le terre ai vicini.", "Sectores quitados, su tierra a los vecinos." } },
        { "grow", nullptr, { "Sectors grown or shrunk: point:percent, 25-400.", "Secteurs agrandis ou réduits : point:%, 25-400.", "Vergrößerte oder verkleinerte Sektoren: Punkt:%, 25-400.", "Settori ingranditi o ridotti: punto:%, 25-400.", "Sectores agrandados o reducidos: punto:%, 25-400." } },
        { "landpull", nullptr, { "How far high ground pulls the borders, 0-100.", "Attraction du relief sur les frontières, 0-100.", "Zug des Hochlands an den Grenzen, 0-100.", "Attrazione dei rilievi sui confini, 0-100.", "Atracción del relieve sobre las fronteras, 0-100." } },
        { "shape", nullptr, { "original: the land and sectors taken from the original's map.", "original : terres et secteurs pris de la carte d'origine.", "original: Land und Sektoren aus der Originalkarte.", "original: terre e settori presi dalla mappa originale.", "original: tierra y sectores de la mapa original." } },
        { "edges", nullptr, { "One border's own roughness and fractal: a:b:rough:fractal.", "La rugosité et la fractale d'une frontière : a:b:rugosité:fractale.", "Rauheit und Fraktal einer Grenze: a:b:Rauheit:Fraktal.", "Asperità e frattale di un confine: a:b:asperità:frattale.", "Aspereza y fractal de una frontera: a:b:aspereza:fractal." } },
        { "fractal", nullptr, { "A fractal laid over the earth (a Sieve template).", "Une fractale posée sur la terre (un modèle de Sieve).", "Ein Fraktal über der Erde (eine Sieve-Vorlage).", "Un frattale sopra la terra (un modello di Sieve).", "Un fractal sobre la tierra (una plantilla de Sieve)." } },
        { "fpower", nullptr, { "The fractal's power, 1-100.", "La force de la fractale, 1-100.", "Stärke des Fraktals, 1-100.", "La forza del frattale, 1-100.", "La fuerza del fractal, 1-100." } },
        { "fuse", nullptr, { "What the fractal does: 0 raises land, 1 cuts sea, 2 bends borders.", "Effet de la fractale : 0 élève, 1 creuse la mer, 2 plie les frontières.", "Wirkung des Fraktals: 0 hebt Land, 1 schneidet Meer, 2 biegt Grenzen.", "Effetto del frattale: 0 alza terre, 1 scava mare, 2 piega confini.", "Efecto del fractal: 0 eleva tierra, 1 corta mar, 2 dobla fronteras." } },
    };
    inline const Key* Find(const char* key)
    {
        for (const Key& k : Keys)
        {
            const char* a = k.key; const char* b = key;
            while (*a && *a == *b) { a++; b++; }
            if (!*a && !*b) return &k;
        }
        return nullptr;
    }
}
