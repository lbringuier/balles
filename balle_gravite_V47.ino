/*
  balle_gravite_V45.ino : balle de jonglage lumineuse (version 45)
  XIAO nRF52840 Sense + 26 LED APA102 + TPS22919 + bouton

  BOUTON (il est à l'extrémité basse de la balle, sur l'axe des bandes)
   - appui court, balle dans une position normale : animation suivante
   - appui court, bouton tourné VERS LE BAS (cône de 46°) : gamme de couleurs suivante. Les 5 gammes
     s'enchaînent comme les couleurs d'un arc-en-ciel : ARC-EN-CIEL (gamme de départ) -> CHAUDE (rouge,
     orange, jaune) -> VERTE (vert, lagon) -> FROIDE (cyan, bleu) -> VIOLETTE (violet, rose) -> ARC-EN-CIEL...
   - appui long (~1,2 s), position normale : deep sleep (appui court = réveil)
   - appui long, bouton tourné VERS LE BAS (même cône) : luminosité suivante (faible, forte, moyenne...)
  Tous les changements sont nets et immédiats (aucun flash intermédiaire). Quand on change de mode
  (ou au réveil), on retrouve la gamme de départ (PAL_RESET_ON_MODE_CHANGE = 0 pour la garder).

  SEPT ANIMATIONS (chacune existe en 5 gammes de couleurs) - ordre V41
   1. MAIN / AIR (« gravité ») : une couleur dans la main, une autre dès qu'elle est en l'air.
   2. RECEPTION (« impact ») : la balle alterne entre 2 couleurs à chaque réception.
   3. PARABOLE   : un tiers du spectre de l'arc-en-ciel (PARABOLA_SPAN_DEG) le long du vol : la couleur de
                   départ (ORANGE dans la gamme de départ) au lâcher, puis les couleurs suivantes jusqu'au sommet de la
                   parabole, puis les mêmes couleurs en miroir à la descente (retour à la couleur de départ à la
                   réception). Dans la main : couleur de départ. La gamme choisie déplace le début de ce tiers de spectre.
   4. FLAMME (« feu ») : des flammes tournent à l'intérieur de la balle : un volume de feu en 3D (haut/bas, droite/
                   gauche, devant/derrière) qui monte et se vrille, avec de l'orange doré en bas, de l'orange
                   puis du rouge en haut, et des langues de feu différentes sur chaque face. La flamme veut
                   toujours aller vers le haut. Elle réagit au mouvement : elle se penche sous le vent quand
                   on balance la balle, grandit et tourbillonne plus vite quand on la secoue, jaillit du bas
                   vers le haut à chaque choc ou lancer, et devient une boule de feu qui tourbillonne en
                   vol (en chute libre il n'y a plus de "haut"). Un flash court à l'intensité maximale des LED à la
                   réception dans la main, et seulement à la réception (FLAME_FLASH_MS).
   5. STROBE     : couleur fixe dans la main ; en l'air, flashs très rapides à luminosité maximale (un flash toutes les
                   10 ms), et un flash blanc plus long (STROBE_APEX_MS) au sommet de la parabole
                   (arc-en-ciel complet dans la gamme de départ, sinon teintes de la gamme), flashs très courts et très intenses.
   6. COULEUR FIXE (« couleur unie ») : la balle reste allumée d'une seule couleur (une par gamme : blanc chaud, orange, vert, bleu, violet).
   7. GRAVITE-LIQUIDE (« liquide ») : dégradé haut/bas comme un LIQUIDE dans la balle. Dans la main, quand on la secoue (ou à
                   chaque réception) la surface oscille, des vaguelettes mélangent les couleurs, puis tout se
                   remet à plat en ~1 s (SLOSH_*). En l'air : haut/bas bien séparé, et les couleurs s'inversent
                   au sommet de la parabole (le haut devient le bas), et cela reste ainsi, y compris dans la main,
                   jusqu'au sommet du lancer suivant.
   8. HAUTEUR    : couleur de la gamme dans la main ; en l'air, couleur unie selon la hauteur du lancer (~50 cm, ~70 cm, ~1 m).
   9. SYNCHRO    : 5 couleurs ; chaque réception (sur n'importe quelle balle) fait changer la couleur de toutes les balles.
   (en pause : SOMMET = changement de couleur au sommet de la parabole, VITESSE = couleur selon la
    hauteur du lancer. Mets ENABLE_ANIM_APEX / ENABLE_ANIM_SPEED à 1 pour les remettre à la fin de la liste.)

  MODE CHARGE (câble USB branché, la balle se réveille toute seule) : la couleur indique le niveau de
  batterie (rouge vide -> vert plein). Cycle de 3 s : une respiration de 1 s (CHARGE_ON_S), puis 2 s LED
  ÉTEINTES (CHARGE_OFF_S, TPS22919 coupé : le chargeur peut alors terminer sa charge). La mesure de la
  batterie et la lecture du chargeur se font en fin de pause, sans aucune charge sur la batterie.
  Quand la charge est terminée (chargeur "terminé" et batterie >= CHARGE_FULL_V) : LED éteintes en
  permanence = batterie pleine. Veille quand on débranche. Appui court = quitter le mode charge
  (utile pour programmer), appui long = veille.
  Plus aucun tramage aléatoire (c'était lui qui "grésillait") : la luminosité très faible est obtenue avec
  le réglage matériel 5 bits des APA102 (CHARGE_GLOBAL) + les 8 bits de chaque couleur, trames envoyées
  directement en SPI.

  SYNCHRO BLUETOOTH (V25) : toutes les balles qui sont allumées partagent le même mode, la même gamme de
  couleurs et la même luminosité. Quand on change l'un des trois sur une balle, les autres suivent en
  moins d'une demi-seconde. Aucun appairage, aucun mot de passe, aucune adresse : chaque balle annonce en
  permanence son réglage (annonce BLE non connectable) et écoute celles des autres. Un compteur de
  changements décide qui a raison (le plus récent gagne). Une balle qu'on allume reprend le réglage du
  groupe. Même code sur toutes les balles (SYNC_GROUP = même valeur partout).
  V26 : changement quasi simultané. Pendant 1 s après chaque changement, la balle annonce toutes les 20 ms
  (au lieu de 100 ms) et toutes les balles écoutent en continu : elles reçoivent la MÊME annonce au même
  instant et changent ensemble (écart de l'ordre de 20 à 30 ms). Le travail Bluetooth est fait par la puce
  radio et une tâche à part : les calculs de l'accéléromètre, de la parabole, etc. ne sont pas touchés.
  V27 : EXTINCTION GROUPÉE. Un appui long (veille) sur une balle éteint aussi toutes les autres balles
  allumées à portée : elle annonce l'ordre de veille pendant ses 3 flashs rouges, les autres l'entendent,
  flashent en rouge et s'endorment (en le relayant). L'ALLUMAGE ne peut pas être groupé : en deep sleep la
  puce est complètement arrêtée, radio comprise ; seul le bouton (ou le câble USB) la réveille.
  V28 : RESPIRATION DE CHARGE SYNCHRONISÉE. Les balles qui chargent respirent toutes en même temps (chacune
  avec la couleur de sa propre charge). Elles s'échangent seulement la phase du cycle de 3 s (annonces BLE à
  20 ms, écoute à ~15 %) ; la balle d'identifiant le plus grand sert de référence, les autres s'alignent
  doucement dessus. Le cycle ne dépend plus d'un compteur local : LED coupées (TPS à LOW) pendant les 2 s
  sombres, mesure de la batterie en toute fin de cette pause.
  V29 : DÉSYNCHRONISER / RESYNCHRONISER UNE BALLE. Deux boutons enfoncés EN MÊME TEMPS sur deux balles :
    - 2 balles synchronisées : celle dont le bouton a été enfoncé EN DERNIER se désynchronise (1 flash blanc).
      Presque simultané (< GESTURE_TIE_MS) : la balle d'identifiant le plus petit des deux se désynchronise.
      Une balle désynchronisée garde son réglage et ne change plus qu'à son propre bouton : elle n'envoie plus
      son réglage au groupe et ignore celui du groupe. Elle obéit toujours à l'ordre de veille générale.
    - 1 synchronisée + 1 désynchronisée : la désynchronisée rejoint le groupe et en prend le réglage (2 flashs).
    - 2 désynchronisées : les deux rejoignent le groupe (2 flashs).
  Le geste ne change pas de mode et ne déclenche pas la veille. Les deux balles sont d'accord sans horloge
  commune : chacune annonce l'état de son bouton, et la balle d'identifiant le plus grand des deux (l'arbitre)
  décide et annonce qui est concerné. Plusieurs balles peuvent être désynchronisées en même temps, chacune
  indépendante. Une balle désynchronisée qu'on éteint puis rallume est de nouveau synchronisée.
  Une balle qui vient de démarrer ignore les ordres de veille pendant SYNC_SLEEP_IGNORE_MS (ordres périmés).
  V47 : - JEUX : retour à la configuration radio de la V44 (celle où le 6-7 et le Simon démarraient) : la V45 déconnectait le téléphone 0,7 s après le lancement et annonçait en
          « non scannable » pendant tous les jeux ; aucun jeu ne démarrait plus sur les autres balles. Maintenant : le téléphone n'est PAS déconnecté au lancement (6-7 et Simon ;
          le Réflexe le déconnecte comme en V44, une fois les 4 autres balles prêtes) et les annonces de jeu sont « non connectables mais scannables » (nom + service gardés,
          aucun changement du contenu de la réponse d'annonce pendant le jeu : bleAdvSetupGame).
        - ARC-EN-CIEL : dans la main la balle n'est plus éteinte : elle reste très faiblement allumée (RAINBOW_HAND_K) de la couleur par laquelle commencera le prochain vol.
  V46 : - NOUVEL EFFET « ARC-EN-CIEL » (11e effet, tout à la fin) : balle presque éteinte dans la main (V47 : faiblement allumée) ; en l'air, la couleur parcourt toute la gamme du lancer à la
          réception (RAINBOW_SWEEP_DEG degrés de teinte). Chaque lancer démarre sur une autre teinte (+RAINBOW_STEP_DEG) et chaque balle a sa teinte de départ
          (tirée de son identifiant) : les balles en l'air sont de toutes les couleurs, comme sur l'animation de la page d'accueil.
        - FLASHS REFAIT : 5 couleurs qui tournent (FLASHCOL[gamme][5]) ; chaque flash (réception, lancer, sommet) prend la couleur SUIVANTE du cycle à pleine
          intensité (FLASH_MS), puis la balle reste de la teinte PASTEL de ce flash (FLASH_PASTEL) jusqu'au flash suivant. Ex. : réception = flash vert puis vert
          pastel ; lancer = flash rouge puis rouge pastel ; sommet = flash violet puis violet pastel ; réception suivante = couleur suivante, etc.
  V45 : - HAUTEUR : seuils abaissés (cibles 35 / 55 / 75 cm ; seuils 0,45 m et 0,65 m).
        - NOUVEL EFFET « FLASHS » (10e effet, tout à la fin) : couleur unie de la gamme ; flash à pleine intensité (80 ms) au lancer, au sommet de la
          parabole et à la réception, 3 couleurs différentes par gamme (FLASHCOL). Réception détectée comme dans l'effet Synchro (boucle 400 Hz).
        - BATTERIE : l'annonce de jonglage passe à 25 octets (SYNC_LEN, dernier octet = batterie : % + 0x80 si sur USB) et l'annonce de charge ('C') à
          10 octets. Le téléphone reçoit le niveau de chaque balle (lignes S et P, dernier champ) ; en mode charge la balle est CONNECTABLE : la page
          affiche le niveau de toutes les balles en charge (lignes C) et « pleine » (charge terminée, on peut débrancher). Mesure : LED éteintes au
          démarrage et en charge (précise) ; en fonctionnement LED allumées (la tension s'affaisse : niveau indicatif, on garde la meilleure des 6 dernières).
        - 6-7 : 6 s (au lieu de 3) pour venir prendre ses balles ; égalité : la balle témoin affiche les 2 couleurs d'équipe en « liquide ».
        - SIMON : il faut SOULEVER la balle (seuils plus hauts : 0,20 g / 1,0 rad/s pendant 80 ms) puis la REPOSER (0,9 s de calme, au moins 0,8 s de prise) :
          le choix est validé à la dépose ; 15 s pour répondre (au lieu de 10).
        - RÉFLEXE : chaque balle s'allume de sa couleur (3,5 s minimum), puis 3 flashs rouges rapides, puis l'attente aléatoire (1 à 5 s), le flash rouge
          de départ, et à la fin toutes les balles prennent la couleur du plus rapide (4,5 s). Annonce du maître rafraîchie toutes les 30 ms (avant 10 ms).
        - CONNEXION : le téléphone est déconnecté juste après le lancement de TOUT jeu (6-7, Réflexe, Simon) : la radio sert au jeu ; les balles en jeu
          ne sont plus connectables ; une balle est « présente » si on l'a entendue depuis 5 s (avant 1,5 s) ; l'échec d'un lancement reste signalé 25 s.
        ATTENTION : annonces plus longues : les 5 balles doivent avoir la V45.
  V44 : NOUVEL EFFET « SYNCHRO » (9e effet, tout à la fin) : 5 couleurs bien différentes ; à CHAQUE réception, sur n'importe
        quelle balle du groupe, TOUTES les balles passent à la couleur suivante, le plus vite possible.
        Fonctionnement : chaque balle porte un compteur d'événements (kCtr) et l'indice de couleur (kIdx, 0..4) dans son annonce
        (SYNC_LEN 22 -> 24 octets). La balle qui rattrape change de couleur TOUT DE SUITE (sans attendre le radio) et lance une
        rafale d'annonces à 20 ms ; chaque balle qui entend un compteur plus récent change de couleur dans la foulée (sans attendre
        le prochain tour de boucle) et RELAIE aussitôt (autre émetteur = autre chemin radio : une balle qui n'a pas entendu la
        première annonce a une 2e chance en quelques ms). Deux réceptions presque simultanées donnent la même couleur partout.
        Latence : boucle de calcul à 400 Hz dans cet effet (SYNCCOL_LOOP_US, avant 250 Hz) et réception détectée en 2 échantillons
        (~5 ms au lieu de ~8 ms) ou en 1 seul échantillon si le choc dépasse SYNCCOL_FAST_G. ATTENTION : annonce plus longue (24 octets) :
        les 5 balles doivent avoir la V44. Les 8 premiers effets ne changent pas.
        Surveillance de la batterie sans blocage : avant, toutes les 10 s, la balle attendait ~21 ms (5 ms + 8 x 2 ms) sans traiter
        les annonces reçues ni détecter de choc ; maintenant la mesure se fait par étapes dans la boucle (même résultat).
  V43 : NOUVEL EFFET « HAUTEUR » (8e effet, tout à la fin de la liste).
        Dans la main : la couleur de la gamme (celle de « Gravité », en main). En l'air : une couleur UNIE qui dépend de la
        HAUTEUR du lancer, choisie dès le lâcher et gardée pendant tout le vol : 3 couleurs par gamme, pour un lancer d'environ
        50 cm, 70 cm ou 1 m. La hauteur est estimée comme le sommet du strobe : temps jusqu'au sommet déduit de la vitesse
        verticale au lâcher (puis hauteur = g.t²/2). Seuils : HEIGHT_T1_M = 0,45 m (en dessous : « 35 cm »), HEIGHT_T2_M = 0,65 m
        (au-dessus : « 1 m »). Réglages : HEIGHT_CAL (facteur correcteur de la hauteur estimée), HEIGHT_HISTORY_WEIGHT (poids du
        vol précédent dans l'estimation : 0 = physique seule). Avec DEBUG_SERIAL, chaque lancer affiche la hauteur estimée et
        la classe : sert à régler les seuils sur une vraie balle. Les 7 premiers effets ne changent pas.
        ATTENTION : les 5 balles doivent avoir la même version (8 effets au lieu de 7).
  V42 : BOLAS QUI RESTENT, JEUX VÉRIFIÉS AU DÉPART, RÉFLEXE AVEC 4 CLIGNOTEMENTS.
        (1) BOLAS : le plan d'entrée en bolas lancé depuis le téléphone (ordre à l'autre balle, puis changement de groupe de la
            balle connectée) va maintenant jusqu'au bout MÊME SI LE TÉLÉPHONE SE DÉCONNECTE en cours de route (avant, la
            déconnexion annulait le plan : une balle partait en bolas, l'autre restait au jonglage). Une balle seule en
            bolas ne redevient balle de jonglage qu'après BOLAS_ORPHAN_MS = 30 s sans entendre son groupe (et jamais tant
            qu'un téléphone est connecté) : éteindre le téléphone ne change rien aux 2 balles.
        (2) JEUX 6-7 / RÉFLEXE / SIMON : le maître vérifie que les 4 autres balles ont répondu (GAME_JOIN_MS = 4 s). Sinon la
            partie est ANNULÉE proprement (toutes les balles reviennent au jonglage) et le téléphone en est informé (drapeau 32
            + nombre de balles qui ont répondu dans l'état S : la page affiche « 2 balles sur 4 ont répondu »). Avant, le maître
            jouait seul (une balle clignotait, les 4 autres gardaient leurs couleurs) ou attendait 40 s.
            S'il y a plus de 4 balles à portée au lancement, le maître garde les 4 au signal le plus fort (avant : erreur).
        (3) RÉFLEXE : au lancement, les 5 balles clignotent 4 fois en rouge ensemble (signal de début), puis attendent d'être
            immobiles, puis le délai aléatoire, puis le flash rouge rapide commun. Le téléphone est déconnecté dès que les
            4 balles ont répondu (la radio est libre pour la mesure).
        (4) SIMON : balles pas encore immobiles = couleur faible ; balles immobiles = éteintes (on voit quelle balle poser).
            Pause entre deux manches 1,0 s après la dépose (avant 1,2 s). Attente d'immobilité limitée à 20 s (avant 40 s).
  V41 : NOUVEL ORDRE DES EFFETS, STROBE PLUS ESPACÉ, SYNCHRO DURCIE (analyse Bluetooth).
        (1) ORDRE DES EFFETS (appui court = effet suivant) : 1 MAIN/AIR (« gravité »), 2 RÉCEPTION (change de couleur à
            l'impact), 3 PARABOLE (départ ORANGE : orange -> jaune -> vert au sommet), 4 FLAMME (« feu »), 5 STROBE,
            6 COULEUR FIXE (« couleur unie »), 7 GRAVITÉ-LIQUIDE (« liquide », en dernier). Les numéros envoyés par le
            téléphone (A<n>) suivent ce nouvel ordre : la page commande_balles_V41.html va avec ce croquis.
            TOUTES LES BALLES DOIVENT ÊTRE REPROGRAMMÉES (sinon l'ordre diffère d'une balle à l'autre).
        (2) STROBE PLUS ESPACÉ : un flash toutes les 10 ms (100 flashs/s) au lieu de 6 ms (167/s) : STROBE_EVERY (nombre de
            calculs entre deux flashs) x STROBE_LOOP_US. Le calcul du mouvement garde un pas de 5 ms (comme en V18).
            La teinte avance de la même quantité à chaque flash (STROBE_RAINBOW_HZ ramené à 15 : 54 degrés par flash).
        (3) ANALYSE BLUETOOTH (banc 5 balles, pertes radio jusqu'à 40 %, « ombres » radio de 0,1 à 1,2 s à 95 % de perte) :
            - la synchro converge toute seule : médiane 6 à 80 ms, pire cas 600 ms ; aucune balle ne reste en retard
              tant qu'elle entend les autres (chaque balle ré-annonce l'état du groupe 10 fois par seconde) ;
            - CORRECTION 1 : si l'écoute Bluetooth d'une balle s'arrête en silence, elle ne suivait plus pendant ~3 s
              (chien de garde SYNC_WATCHDOG_MS = 3000). Il est ramené à 1000 ms (les relances d'une pièce vide ne sont
              pas inscrites au journal).
            - CORRECTION 2 : une balle restée SEULE en mode bolas (elle avait manqué l'ordre de sortie, l'autre balle étant
              déjà repartie) ne rejoignait jamais le groupe : c'est exactement « une balle qui ne suit pas les 4 autres ».
              Elle redevient balle de jonglage seule après BOLAS_ORPHAN_MS (4 s) sans entendre personne de son groupe
              (3 flashs blancs).
            - Autres causes possibles d'une balle qui « ne suit pas », visibles sur la page : balle DÉSYNCHRONISÉE par un
              geste à 2 boutons involontaire (1 flash blanc) ; balle encore en mode bolas / en jeu.
  V40 : JEU DU SIMON + page web avec les bolas.
        (1) SIMON (nouveau jeu, 5 balles) : lancement depuis le téléphone (commande M) OU en appuyant sur les 5 boutons,
            les 5 balles TÊTE EN BAS (tête en haut = mode réflexe, comme avant). Quand les 5 balles sont immobiles depuis 1 s,
            toutes les balles sont éteintes et une balle s'allume 1 s d'une couleur ; puis le joueur doit toucher cette balle
            (elle s'allume tant qu'on la tient, jusqu'à ce qu'on la repose). Manche suivante : la suite s'allonge d'une balle
            (1 s par balle, 0,3 s d'écart), puis toutes sont éteintes et le joueur reproduit la suite dans l'ordre. La partie
            s'arrête à la première erreur : la balle touchée à tort passe 0,6 s au rouge, puis clignote en blanc autant de fois
            que de manches réussies. Plus de 10 s sans toucher de balle = fin de partie (la balle attendue clignote).
            Les couleurs des balles : bleu, vert, jaune, rose, cyan (SIMON_COLORS), une par balle (ordre des identifiants).
            Annonce de type 'S' (24 octets, comme les jeux 6-7 et réflexe) ; le maître (balle du téléphone, ou identifiant le
            plus grand avec les 5 boutons) tient toute la partie, les autres annoncent seulement "immobile / touchée".
        (2) Téléphone : commande M (lance le Simon), drapeau d'état 16 = Simon en cours.
        (3) Le déclenchement à 5 boutons dépend de l'orientation : 5 balles tête en bas = Simon ; sinon = réflexe (inchangé).
        La page "commande_balles_V40.html" : vue bolas, choix jonglage / bolas / balle seule, jeux bonus en petit, Simon.
        Les annonces radio sont les mêmes qu'en V39 (balles V39 et V40 compatibles entre elles pour le jonglage, mais le
        Simon demande 5 balles en V40).
  V39 : RETOURS DE LA V38.
        (1) LA PAGE VOYAIT MOINS DE BALLES QUE LES BOUTONS : la balle connectée envoyait son état au téléphone en rafale
            (1 ligne "S" + 1 ligne par balle, d'un coup) ; la pile Bluetooth n'accepte que 3 notifications par intervalle de
            connexion, le reste était perdu : la page ne voyait jamais les 4 autres balles. Maintenant UNE ligne toutes les
            120 ms (PHONE_LINE_MS) à tour de rôle, et une balle reste "présente" 4 s (PHONE_PEER_MS) au lieu de 1,5 s.
            Chaque ligne "P" donne aussi l'animation, la gamme et la luminosité de la balle (la page les anime en direct).
        (2) MODE BOLAS AVEC PLUS DE 2 BALLES : l'arbitre changeait de groupe radio 0,15 s après son ordre, que l'autre balle
            l'ait reçu ou non (avec 5 balles qui annoncent en même temps, un ordre sur 20 ms de rafale pouvait se perdre :
            une seule balle passait en bolas). Maintenant l'autre balle ACCUSE RÉCEPTION (drapeau 8 de son annonce : "je change
            de groupe dans 0,2 s") ; l'arbitre répète l'ordre toutes les 0,45 s tant qu'il n'a pas l'accusé (2 fois), puis change
            de groupe en même temps qu'elle. Le téléphone utilise des ordres "entrer / sortir" (pas de double bascule possible).
        (3) CHOIX BALLE PAR BALLE depuis le téléphone : nouvelle commande X<id><anim><gamme><lum> (la balle se détache du
            groupe avec son propre réglage) et J<id> (une balle précise rejoint le groupe). Annonce 22 octets (SYNC_LEN)
            avec les paramètres de l'ordre : toutes les balles doivent être en V39 ou plus.
        (4) 6-7 : les couleurs de départ (équipe A bleue x2, équipe B rose x2, balle témoin jaune x1) s'affichent maintenant
            à bonne luminosité (GAME_LEVEL_LOBBY) pendant les 3 s d'attente : avant elles étaient très faibles.
  V38 : PILOTAGE PAR TÉLÉPHONE. Chaque balle est maintenant connectable (nom "Balle-XXXX", service UART Nordic). La page web
        "commande_balles_V40.html" (Chrome sur Android, Bluetooth Web) se connecte à UNE balle, au choix ; celle-ci exécute les ordres
        et les relaie aux autres par la synchro habituelle : animation, gamme, luminosité, jeu 6-7, mode réflexe, mode bolas
        (2 balles au choix), repérage d'une balle (3 flashs blancs), resynchronisation, extinction de toutes les balles.
        Les boutons marchent toujours comme avant. Pendant la connexion la balle continue d'annoncer (annonce non connectable).
        Pendant une manche de réflexe le téléphone est déconnecté (la radio doit rester libre) ; il suffit de se reconnecter après.
        Le jeu 6-7 lancé depuis le téléphone : la balle connectée est la balle témoin, il faut 4 autres balles à portée.
        Réglages : section "Pilotage par téléphone" (PHONE_ENABLED = 0 pour tout retirer). Aucun appairage, aucun code :
        toute personne à portée avec la page peut commander les balles.
  V37 : MODE FLAMME. (1) Plus de flash au lancer : le flash blanc ne part plus qu'à la RÉCEPTION de la balle dans la main.
        (2) Teinte plus orange (moins de jaune : la palette d'origine tirait sur l'ambre/jaune), un peu plus vivante :
        les langues montent et tournent ~20 % plus vite, la chaleur réagit plus vite, la respiration est plus marquée
        et chaque LED a un petit scintillement rapide à elle (FLAME_SPARK, comme les étincelles de Fire2012).
        Valable aussi pour le feu du mode bolas. Les gammes verte/froide/violette/chaude gardent leur teinte.
  V36 : LANCER LE JEU 6-7 / LE RÉFLEXE PLUS FACILEMENT. Appuyer "en même temps" sur 4 boutons à la main, c'est en réalité
        150 à 400 ms d'écart : les 2 premiers appuis déclenchaient le geste à 2 boutons (la dernière balle pressée se
        désynchronise = 2 flashs blancs) avant l'arrivée des suivants, et le jeu ne partait pas. Maintenant :
          - le geste à 2 boutons attend 0,5 s (GESTURE_WAIT_MS) avant de se décider : un 3e bouton dans ce délai l'annule ;
          - les 4 boutons doivent rester enfoncés 0,5 s (GAME_TRIGGER_HOLD_MS) pour lancer le 6-7 (le temps que le 5e arrive : réflexe) ;
          - un bouton annoncé "enfoncé" reste valable 0,7 s sans nouvelles (GAME_DOWN_STALE_MS) : un paquet radio perdu ne remet plus tout à zéro ;
          - avant le départ du 6-7, les couleurs des équipes restent affichées 3 s (GAME_LOBBY_MS), puis compte à rebours 3-2-1 et "top" de la balle témoin.
  V35 : MODE RÉFLEXE (voir la section JEUX / MODE RÉFLEXE) : les 5 boutons enfoncés en même temps lancent une manche. Chaque
        balle prend une couleur, on les pose, et quand elles sont toutes immobiles elles flashent en rouge EN MÊME TEMPS
        (instant annoncé à l'avance sur une horloge commune, pas "à la réception d'un message") ; la première balle attrapée
        gagne, toutes prennent sa couleur 2 s, puis retour au jonglage. Pour ne pas confondre avec le jeu 6-7, celui-ci
        attend maintenant 0,3 s avec 4 boutons enfoncés (GAME_TRIGGER_HOLD_MS) : le temps que le 5e bouton arrive.
  V34 : MODE BOLAS (voir la section JEUX / MODE BOLAS) : 2 balles reliées à un fil, boutons enfoncés ensemble TÊTE EN BAS
        = elles quittent le groupe de jonglage et passent en bolas (3 animations : tricolore, feu, arc-en-ciel) ; même geste
        pour revenir au jonglage. L'angle de la balle sur son orbite est estimé (gyroscope + accéléromètre) : les couleurs
        dépendent de l'angle, pas du temps, donc l'image est la même quelle que soit la vitesse de rotation.
  V33 : JEU "6-7" (voir la section JEUX) : 4 boutons enfoncés en même temps sur 4 balles lancent une partie de
        10 s à 2 joueurs (2 balles chacun) avec une 5e balle "témoin". Le code est maintenant rangé ainsi :
          RÉGLAGES - BANDE LED - IMU - BATTERIE - MATHS 3D - ORIENTATION - ANIMATIONS DE JONGLE (+ renderJuggling)
          - SYNCHRO BLUETOOTH - JEUX (6-7 ; place prévue pour d'autres jeux, dont les bolas) - VEILLE - BOUTON
          - MODE CHARGE - BOUCLE (loopGravity : IMU + orientation, puis jonglage OU jeu).
        Pour que le geste à 2 boutons ne se déclenche pas pendant qu'on appuie sur 4 boutons, la décision de
        désynchroniser/resynchroniser attend GESTURE_WAIT_MS (0,2 s) et s'annule si un 3e bouton s'enfonce.
  V32 : la balle qu'on désynchronise passe, juste après le flash blanc, au mode suivant (comme un appui normal sur son
        bouton) : elle a donc tout de suite une apparence différente du groupe (GESTURE_NEXT_MODE).
  V31 : correction de compilation de la V30 (types dans les signatures de fonctions).
  V30 : FIABILITÉ ET DÉLAIS DE LA SYNCHRO.
    - Chien de garde de l'écoute : si le Bluetooth cesse d'envoyer des annonces reçues (écoute bloquée, erreur de
      reprise), l'écoute est relancée toute seule ; l'émission est aussi surveillée.
    - Réparation : si une balle reçoit un réglage de même compteur et même auteur que le sien mais différent, elle
      prend le réglage reçu (une balle ne reste jamais "coincée" sur une autre couleur que le groupe).
    - Moins de trafic parasite : paquets identiques du même émetteur filtrés dès la réception ; une balle qui relaie
      un réglage le fait moins fort (SYNC_RELAY_*) que celle qui l'a émis.
    - Puissance d'émission +4 dBm (SYNC_TX_DBM) : meilleure portée pour une balle qui reçoit mal.
    - JOURNAL + STATISTIQUES par le port série USB (115200 bauds) : envoyer la lettre  l  (journal des derniers
      événements : changements locaux, réglages reçus, gestes, désynchronisations avec leur cause, relances Bluetooth)
      ou  s  (statistiques : annonces reçues, puissance du signal de chaque autre balle, écart maximal de la boucle).
  Les veilles automatiques (batterie faible, retrait du câble USB) ne concernent que la balle elle-même.

  AU DÉMARRAGE : la balle s'allume 0,5 s d'une couleur qui indique la batterie.

  PRINCIPE
   - le gyroscope fait tourner un vecteur "haut" dans le repère de la balle
     (il continue de fonctionner en vol) ; l'accéléromètre le recale doucement
     quand il mesure ~1 g ;
   - GRAVITE : chaque LED connaît la zone de la sphère qu'elle éclaire ;
     la luminosité est compensée selon la distance à la coque ;
   - SUIVI DU VOL (animations 1, 2, 4) : dans la main, on intègre
     l'accélération verticale pour connaître la vitesse verticale ; le lâcher =
     chute libre (|a| ~ 0 g) ; la réception = pic d'accélération. Après chaque réception
     la vitesse est remise à zéro (l'impact sature l'accéléromètre) ;
   - FLAMME : même principe que GRAVITE, mais avec un volume en 3D : on mémorise aussi un axe horizontal
     (fixe dans le monde, suivi par le gyroscope), donc chaque LED connaît sa position haut/bas,
     droite/gauche et devant/derrière. La chaleur = profil vertical (chaud en bas, froid en haut)
     déformé par un bruit 3D qui monte et tourne autour de l'axe vertical (les langues de feu) ;
     inertie thermique asymétrique (elle s'allume vite, s'éteint lentement, comme dans Fire2012) ;
     la chaleur donne la couleur par une palette noir -> rouge -> orange -> jaune -> blanc.
   - PARABOLE : au lâcher, on estime le temps jusqu'au sommet ; la teinte avance de 0 à 1 jusqu'au
     sommet puis redescend symétriquement.
   - ACCÉLÉROMÈTRE : réglé sur sa plage maximale (+-16 g, le maximum de cette puce) ; la saturation
     lors des chocs violents est gérée (vitesse remise à zéro après chaque réception).

  CARTE   : "Seeed XIAO nRF52840 Sense" du paquet "Seeed nRF52 Boards" (pas mbed).
  BIBLIO  : "Adafruit DotStar" + "Adafruit TinyUSB Library" (SPI.h et bluefruit.h sont fournis avec la carte).
  BUILD_MODE : 0 normal | 1 défilé des LED | 2 calibration des axes (déjà faite)
*/

#include <Adafruit_TinyUSB.h>   // nécessaire pour Serial avec ce paquet de cartes
#include <bluefruit.h>           // Bluetooth (fourni avec la carte) : synchro entre balles
#include <stdio.h>               // snprintf (état envoyé au téléphone)
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_DotStar.h>
#include <nrf_gpio.h>
#include <nrf_sdm.h>
#include <nrf_soc.h>
#include <math.h>
#include <string.h>

// ============================ RÉGLAGES ============================
#define BUILD_MODE        0      // 0 = normal | 1 = défilé des LED | 2 = calibration des axes

#define NUM_LEDS          26
#define STRIP_ORDER       DOTSTAR_BGR      // même valeur que dans balle_test.ino
// Luminosité : 3 niveaux (0..255), changés par un appui court quand le bouton est orienté vers le BAS
const uint8_t BRIGHT_LEVELS[3] = {16, 40, 100};      // faible / moyen (= l'ancien réglage) / fort
uint8_t brightIdx = 1;                               // niveau courant (moyen au démarrage)
const uint8_t BOLAS_LEVELS[3] = {40, 110, 255};      // mode bolas : faible / moyen / fort (une balle qui tourne vite a besoin de plus de lumière)
bool bolasOn = false;                                // true = mode bolas (2 balles reliées à un fil)
#define BRIGHTNESS        (bolasOn ? BOLAS_LEVELS[brightIdx] : BRIGHT_LEVELS[brightIdx])
// Direction du bouton dans le repère de la balle : il est à l'extrémité basse, sur l'axe (-Y)
const float BUTTON_DIR[3] = {0.0f, -1.0f, 0.0f};
// "Bouton vers le bas" = le bouton fait moins que cet écart avec la verticale descendante.
// cosinus de l'angle : -0,70 = cône de 46° (V21) ; -0,80 = 37° (V20) ; -0,90 = 26° (plus restreint) ; -0,60 = 53°
#define BTN_DOWN_COS      -0.70f

// Les couleurs de chaque animation sont dans la structure Palette plus bas.
#define BLEND_WIDTH       0.45f    // largeur de la zone de dégradé autour de l'équateur
                                   // (0 = frontière nette ; 1 = dégradé sur toute la balle)

// --- Repère du capteur : résultat de BUILD_MODE 2 (à recopier) ---
// Calibration du 6 déc. 2026, arrondie aux valeurs théoriques : le capteur est aligné sur le prisme
// (axe du prisme = axe X du capteur, bandes A/B/C à 30°/150°/270° dans le plan Y-Z du capteur).
#define IMU_TO_BALL       { {0.0f,0.8660254f,0.5f}, {1.0f,0.0f,0.0f}, {0.0f,0.5f,-0.8660254f} }
#define FACE_B_SIGN       -1       // +1 ou -1

// --- Géométrie (mm) : à ajuster d'après ton CAD ---
#define BALL_R_MM         34.0f    // rayon intérieur de la coque
#define LED_PITCH_MM      7.0f     // pas entre 2 LED d'une bande (144 LED/m = 6,94)
#define FACE_R_MM         5.0f     // distance axe du prisme -> LED d'une bande
#define END_Y_MM          30.0f    // distance centre -> LED d'extrémité (17, 18, 26)
// Sens des bandes (true = la LED de plus petit numéro est en HAUT) : A = 1..8, B = 9..16, C = 19..25
const bool STRIP_TOP_FIRST[3] = {true, true, true};
// Côté des LED d'extrémité 17, 18, 26 : +1 = haut (côté des LED 1, 9, 17), -1 = bas
const int8_t CAP_SIDE[3] = {+1, +1, -1};

// --- Compensation de luminosité ---
#define COMP_STRENGTH     0.30f    // 0 = aucune ; 1 = compensation physique complète (V4 : 0,40)
#define MIN_GAIN          0.10f    // gain minimal d'une LED
#define GLOBAL_GAIN       0.88f    // niveau des LED du centre (V4 : 1,00)
#define CAP_BOOST         1.50f    // renfort des LED d'extrémité 17, 18, 26 (V4 : 1,00)
// Réglage fin LED par LED (1.0 = inchangé), dans l'ordre 1..26
const float LED_TRIM[NUM_LEDS] = {
  1,1,1,1,1,1,1,1,     // 1..8
  1,1,1,1,1,1,1,1,     // 9..16
  1,1,                 // 17, 18 (extrémités hautes)
  1,1,1,1,1,1,1,       // 19..25
  1                    // 26 (extrémité basse)
};

// --- Filtre d'orientation ---
#define GYRO_SIGN         1.0f     // mets -1 si les couleurs tournent à l'envers (voir test gyro seul)
#define ACC_CORRECTION    1        // 0 = gyro seul (test du signe du gyro : la dérive est lente)
#define ACC_TAU_S         0.5f     // constante de temps de recalage par l'accéléromètre
#define ACC_GATE_G        0.25f    // l'accéléromètre n'est écouté que si |a| = 1 g +- ce réglage
#define SPIN_REF_DPS      500.0f   // plus la balle tourne vite, moins on écoute l'accéléromètre
#define LOOP_US           4000     // période de calcul (250 Hz)

// --- Animations en pause (mets 1 pour les remettre à la fin de la liste) ---
#define ENABLE_ANIM_APEX   0     // changement de couleur au sommet de la parabole
#define ENABLE_ANIM_SPEED  0     // couleur selon la hauteur du lancer (continue, en pause)
#define ENABLE_ANIM_SYNCCOL 1    // V44 : effet « Synchro » : toutes les balles changent de couleur à chaque réception
#define ENABLE_ANIM_RAINBOW 1    // V46 : effet « Arc-en-ciel » : éteinte dans la main, en l'air la couleur parcourt la gamme du lancer à la réception
#define RAINBOW_SWEEP_DEG  300.0f // V46 : étendue de teinte parcourue pendant un vol (degrés ; 300 = presque tout l'arc-en-ciel, la fin diffère du début)
#define RAINBOW_HAND_K     0.15f  // V47 : dans la main la balle reste faiblement allumée (part de l'intensité du vol) de la couleur du prochain départ
#define RAINBOW_STEP_DEG   72.0f  // V46 : décalage de teinte de départ d'un lancer au suivant (72 = 360/5 : 5 balles = 5 teintes de départ)
#define FLASH_PASTEL       0.55f  // V46 : Flashs : part de blanc ajoutée à la couleur du flash pour obtenir la teinte pastel qui suit (0 = même couleur, 1 = blanc)
#define ENABLE_ANIM_FLASHES 1    // V45 : effet « Flashs » : un flash plein feu au lancer, un au sommet, un à la réception ; sinon couleur unie
#define FLASH_MS            80    // V45 : durée de chaque flash (ms) ; intensité maximale quel que soit le réglage de luminosité
#define SYNCCOL_LOOP_US    2500   // période de calcul dans cet effet (400 Hz ; l'IMU sort 416 échantillons/s) : réception détectée plus vite
#define SYNCCOL_END_S      0.0045f // réception = accélération au-dessus de FLIGHT_END_G pendant 2 échantillons (~5 ms) dans cet effet (FLIGHT_END_S : ~8 ms)
#define SYNCCOL_KICKS      2      // après un événement : l'annonce est redémarrée 2 fois de plus (une relance du même paquet)...
#define SYNCCOL_KICK_MS    7      // ... toutes les 7 ms (au lieu d'attendre l'intervalle de 20 ms) : une perte coûte 7 ms au lieu de 20
#define SYNCCOL_FAST_G     2.0f   // ... ou 1 seul échantillon au-dessus de ce seuil (g) : choc franc, détecté tout de suite
#define ENABLE_ANIM_HEIGHT 1     // V43 : couleur en l'air selon la hauteur du lancer, par paliers (~50 cm, ~70 cm, ~1 m)

// --- Animation SOMMET : changement de couleur au sommet de la parabole ---
#define HUE_STEP_DEG      150.0f   // saut de teinte à chaque sommet (150 = 2 couleurs successives très différentes,
                                   // et toute la roue de 30° en 30° au bout de 12 sommets ; 120 = 3 couleurs)
#define FADE_MS           120      // durée du fondu de couleur (0 = changement instantané)
#define FREEFALL_G        0.45f    // |a| sous ce seuil = la balle est en chute libre
#define FF_MIN_S          0.030f   // ... pendant au moins cette durée = lancer détecté
#define FLIGHT_END_G      0.80f    // |a| au-dessus de ce seuil = rattrapage
#define FLIGHT_END_S      0.008f   // ... pendant au moins cette durée
#define MIN_THROW_VZ      0.8f     // m/s : en dessous, pas de sommet (chute, lancer horizontal)
#define MAX_VZ            12.0f    // m/s : limite de sécurité de l'intégration
#define VZ_LEAK_S         1.0f     // l'intégrale s'efface lentement quand |a| ~ 1 g (balle posée / portée)
#define HISTORY_WEIGHT    0.6f     // 0 = physique seule ; sinon mélange avec la moitié du vol précédent (V20 : 0,4)
#define APEX_TIME_SCALE   0.75f    // le sommet estimé arrivait trop tard (vidéo) : on raccourcit le délai lâcher -> sommet ; 1 = sans correction
#define IMU_RADIUS_M      0.015f   // distance approximative IMU -> centre de la balle : sert à compenser la
                                   // force centrifuge vue par l'IMU quand la balle tourne vite en vol
#define CATCH_SETTLE_S    0.12f    // après une réception : aucun nouveau lancer détecté (rebonds de l'impact),
                                   // puis la vitesse verticale est remise à zéro

// --- Gammes de couleurs : 5, choisies par appui court bouton vers le bas ---
// Teinte en degrés sur la roue : 0 rouge, 60 jaune, 120 vert, 180 cyan, 240 bleu, 300 magenta.
struct Palette {
  uint8_t hand[3], air[3];          // animation 1 : dans la main / en l'air
  uint8_t altA[3], altB[3];         // animation 2 : couleurs alternées à chaque réception
  float gradTop, gradBottom;        // animation 3 : teinte du haut et du bas (le dégradé passe par les teintes intermédiaires)
  float arcLo;                      // animation 4 : teinte de départ (au lâcher) ; la teinte au sommet = arcLo + PARABOLA_SPAN_DEG
  uint8_t flame[7][3];              // animation 5 : couleur de la flamme pour une chaleur de 0 (éteint) à 1 (brûlant)
  uint8_t strobeHand[3];            // animation 6 : couleur dans la main
  float strobeLo, strobeSpan;       // animation 6 : flashs entre teinte lo et lo+span (span 360 = arc-en-ciel complet)
  uint8_t solid[3];                 // animation 7 : couleur fixe
  uint8_t hgt[3][3];                // animation 8 : couleur en l'air pour un lancer d'environ 50 cm, 70 cm, 1 m (dans la main : hand)
};
#define HEIGHT_T1_M            0.45f   // V45 : lancers de moins de 0,45 m : 1re couleur (~35 cm)
#define HEIGHT_T2_M            0.65f   // V45 : de 0,45 à 0,65 m : 2e couleur (~55 cm) ; au-dessus : 3e couleur (~75 cm)
#define HEIGHT_CAL             1.00f   // facteur correcteur de la hauteur estimée (1,10 si la balle sous-estime de 10 %...)
#define HEIGHT_HISTORY_WEIGHT  0.25f   // poids du vol précédent dans l'estimation de la hauteur (0 = physique seule ; le sommet du strobe utilise HISTORY_WEIGHT)
#define PARABOLA_SPAN_DEG  100.0f    // partie du spectre parcourue entre le lâcher et le sommet (100 = un tiers de l'arc-en-ciel visible)
#define PAL_RESET_ON_MODE_CHANGE 1   // 1 = retour à la gamme de départ à chaque changement d'animation
const float FLAME_STOPS[7] = {0.0f, 0.12f, 0.30f, 0.55f, 0.78f, 0.92f, 1.0f};   // chaleurs des 7 couleurs de flamme
#define PAL_COUNT 5
const Palette PAL[PAL_COUNT] = {
  { // 0 : ARC-EN-CIEL (gamme de départ)
    {0, 60, 255}, {255, 90, 0},              // bleu dans la main, orange en l'air
    {255, 0, 160}, {0, 255, 120},            // magenta / vert menthe
    180.0f, 320.0f,                          // cyan -> bleu -> violet -> magenta
    25.0f,                                   // parabole : ORANGE au lâcher -> jaune -> vert au sommet (V41 : base orange ; V40 : vert -> cyan -> bleu)
    {{0,0,0}, {50,5,0}, {200,38,0}, {255,70,0}, {255,90,0}, {255,108,0}, {255,140,10}},    // flamme : feu orange (V37 : plus orange, moins jaune)
    {0, 255, 40}, 0.0f, 360.0f,
    {255, 215, 160},               // couleur fixe : blanc chaud
    {{0, 255, 70}, {255, 200, 0}, {255, 0, 40}}      // hauteur : vert (50 cm), jaune (70 cm), rouge (1 m) ; bleu dans la main
    // vert dans la main ; flashs de tout l'arc-en-ciel
  },
  { // 1 : CHAUDE
    {255, 30, 0}, {255, 170, 0},             // rouge braise dans la main, ambre en l'air
    {255, 0, 60}, {255, 160, 0},             // cramoisi / ambre
    55.0f, -15.0f,                           // jaune -> orange -> rouge -> rose-rouge
    -30.0f,                                  // parabole : rose -> rouge -> orange -> jaune
    {{0,0,0}, {70,0,0}, {190,10,0}, {255,40,0}, {255,90,0}, {255,150,20}, {255,215,90}},    // flamme : lave, plus rouge-orange
    {255, 60, 0}, -10.0f, 70.0f,
    {255, 70, 0},               // couleur fixe : orange
    {{255, 0, 110}, {255, 170, 0}, {255, 255, 180}}   // hauteur : rose, ambre, blanc chaud ; rouge braise dans la main
    // orange dans la main ; flashs rouge -> jaune
  },
  { // 2 : VERTE (nature, lagon)
    {40, 255, 40}, {0, 200, 220},            // vert dans la main, turquoise en l'air
    {120, 255, 0}, {0, 255, 160},            // citron vert / menthe
    70.0f, 175.0f,                           // jaune-vert -> vert -> turquoise
    80.0f,                                   // parabole : jaune-vert -> vert -> cyan
    {{0,0,0}, {0,38,8}, {0,140,30}, {20,230,60}, {110,255,40}, {190,255,60}, {240,255,150}},   // flamme verte (cuivre)
    {0, 255, 100}, 80.0f, 100.0f,
    {30, 255, 40},               // couleur fixe : vert
    {{0, 230, 200}, {255, 230, 0}, {255, 40, 0}}      // hauteur : turquoise, jaune, rouge-orange ; vert dans la main
    // vert dans la main ; flashs vert -> cyan
  },
  { // 3 : FROIDE
    {10, 40, 255}, {0, 230, 230},            // bleu profond dans la main, turquoise en l'air
    {40, 0, 255}, {0, 220, 255},             // indigo / cyan
    165.0f, 270.0f,                          // vert d'eau -> cyan -> bleu -> violet
    170.0f,                                  // parabole : cyan -> bleu -> violet
    {{0,0,0}, {0,0,50}, {0,20,170}, {0,100,255}, {40,200,255}, {140,235,255}, {235,252,255}},   // flamme bleue
    {0, 120, 255}, 170.0f, 110.0f,
    {10, 70, 255},               // couleur fixe : bleu
    {{0, 220, 255}, {150, 60, 255}, {235, 250, 255}} // hauteur : cyan, violet, blanc glacé ; bleu profond dans la main
    // bleu dans la main ; flashs cyan -> violet
  },
  { // 4 : VIOLETTE (violet, rose)
    {140, 0, 255}, {255, 0, 160},            // violet dans la main, rose en l'air
    {170, 0, 255}, {255, 40, 140},           // violet / rose vif
    335.0f, 255.0f,                          // indigo -> violet -> magenta -> rose
    250.0f,                                  // parabole : bleu-violet -> violet -> magenta -> rose
    {{0,0,0}, {40,0,60}, {130,0,200}, {230,0,160}, {255,70,90}, {255,170,60}, {255,235,180}},  // feu magique : violet -> magenta -> orange
    {200, 0, 255}, 255.0f, 100.0f,
    {170, 0, 255},               // couleur fixe : violet
    {{255, 0, 150}, {255, 80, 0}, {255, 240, 0}}      // hauteur : rose, orange, jaune ; violet dans la main
    // violet dans la main ; flashs indigo -> rose
  }
};
uint8_t palIdx = 0;                  // gamme courante
const char *PAL_NAME[PAL_COUNT] = {"arc-en-ciel", "chaude", "verte", "froide", "violette"};

#define SOLID_FADE_MS     0        // durée du changement de couleur (0 = net et instantané ; 50 = fondu très court)
#define CATCH_MIN_S       0.12f    // un vol plus court que ça n'est pas compté comme une réception

// --- Animation 4 : couleur fixe dans la main, flashs rapides en l'air ---
#define STROBE_LEVEL        255      // luminosité des flashs (0..255)
#define STROBE_LOOP_US      5000     // pas de calcul pendant un vol en strobe (V18 : 5000)
#define STROBE_EVERY        2        // un flash tous les STROBE_EVERY calculs : 2 = un flash toutes les 10 ms = 100 flashs/s (V40 : 6 ms = 167/s ; 1 = 5 ms, 3 = 15 ms)
#define STROBE_PERIOD_US    (STROBE_LOOP_US * STROBE_EVERY)   // période d'un flash
#define STROBE_ON_US        500      // durée allumée de chaque flash : très court (V17 : 1200) ; ne descend pas sous ~350
#define STROBE_WHITE        0.20f    // part de blanc ajoutée à la couleur du flash (plus d'éclat) ; 0 = couleurs pures
#define STROBE_APEX_MS      30       // flash blanc au sommet de la parabole, intensité maximale (0 = aucun)
#define STROBE_APEX_LEVEL   1.0f     // intensité du flash blanc : 1 = maximum (26 LED blanches à fond = ~1,5 A pendant le flash) ; 0.7 = moins gourmand
#define STROBE_RAINBOW_HZ   15.0f    // tours complets d'arc-en-ciel par seconde (V41 : 54 degrés par flash comme avant : 360 x 15 x 0,010)
#define STROBE_SPATIAL_DEG  180.0f   // écart de teinte entre le haut et le bas de la balle (0 = couleur unie)

// --- Animation VITESSE (en pause) : couleur selon la hauteur du lancer ---
const uint8_t COLOR_SPEED_HAND[3] = {255, 255, 255};   // couleur dans la main (blanc)
#define SPEED_H_MIN_M       0.10f    // hauteur (m) du lancer qui donne la teinte SPEED_HUE_LOW
#define SPEED_H_MAX_M       2.00f    // hauteur (m) du lancer qui donne la teinte SPEED_HUE_HIGH
#define SPEED_HUE_LOW       0.0f     // teinte d'un lancer bas : 0 = rouge
#define SPEED_HUE_HIGH      270.0f   // teinte d'un lancer haut : 270 = violet (rouge, orange, jaune, vert, cyan, bleu, violet)

// --- Animation 5 : FLAMME ---
#define FLAME_FRAME_MS      16       // une image toutes les 16 ms (~60 images/s)
#define FLAME_TOP_HEAT      0.12f    // chaleur du haut de la balle : 0 = noir ; 0,2 = rouge braise ; 0,3 = rouge vif
#define FLAME_SCALE         1.5f     // taille des remous : plus grand = plus de langues plus petites
#define FLAME_AMP           4.0f     // force des remous : plus grand = des différences plus marquées entre les faces
#define FLAME_RISE          1.8f     // vitesse de montée des langues de feu
#define FLAME_SWIRL         1.35f     // rotation des remous autour de l'axe vertical (rad/s) : "ça tourne"
#define FLAME_TWIST         1.6f     // vrille : le haut tourne à une autre vitesse que le bas
#define FLAME_CONTRAST      0.85f    // contraste : 0 = aucun ; 1 = fort (les zones sombres s'assombrissent, les claires s'éclaircissent)
#define FLAME_FLICKER       0.12f    // "respiration" globale de la flamme (0 = aucune)
#define FLAME_TAU_UP_S      0.025f   // la chaleur monte vite...
#define FLAME_TAU_DOWN_S    0.100f   // ... et redescend lentement (comme le refroidissement de Fire2012)
#define FLAME_SPARK         0.16f   // scintillement rapide propre à chaque LED (amplitude en chaleur, 0 = aucun) : rend la flamme plus vivante
#define FLAME_SPARK_HZ      9.0f    // vitesse de ce scintillement (variations par seconde)
#define FLAME_FLASH_MS      20       // flash à la RÉCEPTION dans la main uniquement (V37 : plus de flash au lancer), intensité maximale, très court (V19 : 30 ; 0 = aucun flash)
#define FLAME_FLASH_MIN_AIR_S 0.12f  // durée minimale passée en l'air pour que la retombée compte comme une réception
#define FLAME_FLASH_WHITE   0.20f    // 0 = flash de la couleur la plus chaude de la flamme ; 1 = blanc (26 LED blanches à fond = ~1,5 A : à garder bas)
#define FLAME_BOOST_S       1.00f    // durée du jaillissement après un choc : c'est lui qui fait durer l'effet après le flash (V18 : 0,55)
#define FLAME_IMPACT_G      2.0f     // un pic d'accélération au-dessus de ça = la flamme jaillit
#define FLAME_WIND_TAU_S    0.40f    // le "vent" (vitesse estimée) s'oublie en ce temps
#define FLAME_WIND_REF_MS   1.5f     // vitesse (m/s) qui penche la flamme à 45° (plus petit = plus sensible)
#define FLAME_B_TAU_S       0.10f    // réactivité du passage "flamme" <-> "boule de feu" en chute libre

// --- Mode charge (USB) ---
#define CHARGE_MODE_ENABLED 1      // 0 = ignore l'USB
#define CHARGE_LEVEL        4      // luminosité (0..255 = fraction de la pleine puissance) au sommet de la respiration
#define CHARGE_GLOBAL       2      // réglage matériel APA102 (1..31) : 1 = paliers les plus fins ; plus haut = PWM plus rapide mais paliers plus gros
#define CHARGE_ON_S         1.0f   // durée de la respiration (LED allumées)
#define CHARGE_OFF_S        2.0f   // durée LED éteintes entre deux respirations (TPS coupé : le chargeur peut terminer ; mesure en fin de pause)
#define CHARGE_FULL_RECHECK_S 30   // une fois pleine (LED éteintes) : contrôle du chargeur toutes les 30 s, pour repartir en charge si besoin
#define CHARGE_FULL_V       4.00f  // chargeur "terminé" et tension au-dessus de cette valeur = batterie pleine
#define CHARGE_SYNC         1      // 1 = les balles qui chargent respirent ensemble (Bluetooth, ~1 mA) ; 0 = chacune à son rythme
#define CHARGE_SYNC_ADV_MS  20     // pendant la charge : phase du cycle annoncée toutes les 20 ms
#define CHARGE_SYNC_SCAN_INTERVAL_MS 200   // écoute : 30 ms toutes les 200 ms (~15 %), suffisant pour s'aligner en quelques secondes
#define CHARGE_SYNC_SCAN_WINDOW_MS   30
#define CHARGE_SYNC_LATENCY_MS 15  // délai moyen entre la mise à jour de l'annonce et sa réception
#define CHARGE_HIGH_CURRENT 1      // 1 = charge à 100 mA (broche HICHG = P0.13 à LOW) ; 0 = 50 mA, réglage par défaut de la carte

// --- Synchro Bluetooth entre balles ---
#define SYNC_ENABLED        1      // 0 = balle indépendante (Bluetooth jamais démarré)
#define SYNC_GROUP          0x4A   // même valeur sur toutes les balles ; une autre valeur = un autre groupe de balles, qui ne se mélange pas
#define SYNC_ADV_MS         100    // au repos : une annonce toutes les 100 ms
#define SYNC_BURST_ADV_MS   20     // juste après un changement : une annonce toutes les 20 ms...
#define SYNC_BURST_MS       1000   // ...pendant 1 s (le temps que toutes les balles aient reçu)
#define SYNC_SCAN_INTERVAL_MS 100  // écoute continue (fenêtre = intervalle) : aucune annonce n'est manquée
#define SYNC_SCAN_WINDOW_MS 100
#define SYNC_SLEEP_ALL      1      // 1 = l'appui long (veille) sur une balle endort toutes les balles ; 0 = chaque balle reste indépendante
#define SYNC_SLEEP_IGNORE_MS 2000  // après son démarrage, une balle ignore les ordres de veille (ils datent d'avant)
#define GESTURE_ENABLED     1      // 1 = deux boutons enfoncés en même temps sur 2 balles : désynchronise / resynchronise
#define GESTURE_STALE_MS    500    // un bouton annoncé "enfoncé" sans nouvelle depuis plus de 0,5 s est considéré relâché
#define GESTURE_TIE_MS      60     // écart d'appui sous lequel on considère les deux appuis comme simultanés
#define GESTURE_LAT_MS      15     // retard moyen de réception d'une annonce (compensé dans la comparaison des appuis)
#define GESTURE_NEXT_MODE   1      // 1 = la balle désynchronisée passe aussitôt au mode suivant (comme un appui court) ; 0 = elle garde son mode
#define GESTURE_WAIT_MS     500    // la décision du geste à 2 boutons attend 0,5 s : annulée si un 3e bouton s'enfonce (début d'un jeu à 4 boutons)
#define GESTURE_FLASH_MS    90     // durée d'un flash blanc de confirmation (1 flash = désynchronisée, 2 flashs = resynchronisée)
// --- Mode bolas (2 balles reliées à un fil) ---
#define BOLAS_ENABLED       1      // 1 = mode bolas (2 boutons enfoncés ensemble, balles tête en bas)
#define BOLAS_GROUP         0x4B   // groupe radio des 2 balles en mode bolas (différent de SYNC_GROUP : les balles de jonglage ne les entendent pas)
#define BOLAS_ANIMS         3      // tricolore, feu, arc-en-ciel
#define BOLAS_ANIM_FIRE     1      // numéro (0..) de l'animation feu (elle gère elle-même sa luminosité)
#define BOLAS_LOOP_US       2500   // période de calcul en mode bolas (400 Hz) : plus fin que le jonglage, pour une image nette
#define BOLAS_ORPHAN_MS     30000  // une balle seule en mode bolas (aucune annonce de son groupe depuis 30 s, et aucun téléphone connecté) redevient balle de jonglage (V42 : 30 s ; V41 : 4 s)
#define BOLAS_SWITCH_MS     150    // l'arbitre attend 0,15 s avant de changer de groupe radio (le temps que l'autre balle reçoive l'ordre)
#define BOLAS_CLIP_G        15.0f  // au-delà, l'accéléromètre (±16 g) sature : on ne s'en sert plus (le gyroscope garde l'angle)
#define BOLAS_R_DEFAULT     0.55f  // rayon de l'orbite avant la première mesure (m)
#define BOLAS_TAU_FAST_S    0.25f  // recalage de l'angle par l'accéléromètre : constante de temps quand ça tourne (s)
#define BOLAS_TAU_SLOW_S    0.06f  // idem presque à l'arrêt
#define BOLAS_KI            1.5f   // vitesse d'apprentissage de l'erreur d'échelle du gyroscope
#define BOLAS_LAT_S         0.0015f // retard entre le calcul et la lumière (s) : l'angle affiché est avancé d'autant
#define BOLAS_N_SPIN        3.0f   // au-dessus de cette vitesse (rad/s) on suit le plan de l'orbite
#define BOLAS_FLIP_SPIN     4.0f   // rotation inversée détectée au-dessus de cette vitesse (rad/s)
#define BOLAS_RB_FLASHES    24     // arc-en-ciel : nombre de flashs par tour (régulièrement répartis en angle)
#define BOLAS_RB_DUTY       0.5f   // arc-en-ciel : part de l'angle où la balle est allumée (0,5 = flash 1 fois sur 2)
#define BOLAS_FLASH_MIN_RATE 1.5f  // en dessous de cette vitesse (rad/s ~ 0,25 tour/s) : couleur continue, sans flashs
#define BOLAS_FIRE_V_REF    9.0f   // feu : vitesse (m/s) à laquelle la flamme est à son maximum
#define BOLAS_FIRE_LEAN_REF 3.0f   // feu : vitesse (m/s) qui rabat la flamme à 45° vers l'arrière du mouvement
// --- Jeu 6-7 ---
#define GAME_ENABLED        1      // 1 = jeu "6-7" (4 boutons enfoncés en même temps)
#define GAME_TRIGGER_HOLD_MS 500   // les 4 boutons doivent rester enfoncés ensemble pendant 0,5 s (sinon c'est peut-être le début d'un 5e appui : mode réflexe)
#define GAME_DOWN_STALE_MS  700    // un bouton annoncé "enfoncé" sans nouvelle depuis 0,7 s est considéré relâché (un relâchement est de toute façon annoncé tout de suite)
#define GAME_LOBBY_MS       6000   // V45 : couleurs des équipes affichées avant le compte à rebours (6 s pour venir prendre ses 2 balles ; V44 : 3 s)
#define GAME_COUNT_MS       3000   // compte à rebours : 3 clignotements, puis 2, puis 1 (garder 3000)
#define GAME_PLAY_MS        10000  // durée du jeu
#define GAME_RESULT_DELAY_MS 500   // pause après le jeu : les derniers compteurs arrivent
#define GAME_RESULT_MS      3000   // durée d'affichage du résultat
#define GAME_TICK_MS        120    // durée du "tic" de la balle témoin (1 par seconde)
#define GAME_ADV_MS         20     // pendant une partie : une annonce toutes les 20 ms
#define GAME_LAT_MS         15     // retard moyen de réception d'une annonce
#define GAME_COLOR_A        {0, 150, 255}    // équipe A : bleu azur
#define GAME_COLOR_B        {255, 0, 140}    // équipe B : rose
#define GAME_COLOR_W        {255, 190, 0}    // balle témoin : jaune
#define GAME_LEVEL_BASE     30     // luminosité de base d'une balle de joueur (léger)
#define GAME_LEVEL_FLASH    150    // luminosité des flashs (mouvement validé, compte à rebours, résultat)
#define GAME_FLASH_MS       90     // durée du flash d'un mouvement validé
#define GAME_TH_HI          0.15f  // un mouvement = pic d'accélération verticale vers le haut d'au moins 0,15 g...
#define GAME_DC_S           0.6f   // (constante de temps, en s, du retrait de la composante continue)
#define GAME_DROP           0.55f  // ...détecté quand l'accélération retombe à 55 % de son pic
#define GAME_LP_HZ          25.0f  // filtre passe-bas de l'accélération verticale
#define GAME_MIN_GAP_MS     110    // 2 mouvements d'une même balle au moins 110 ms d'écart (9 par seconde au maximum)
#define GAME_VALID_DELAY_MS 40     // la validation attend 40 ms l'annonce de l'autre balle du joueur
#define GAME_ALT_LO         0.25f  // alternance : l'autre main doit avoir bougé entre 25 % et 75 % de ma période avant moi
#define GAME_ALT_HI         0.75f
#define GAME_ALT_MIN_MS     50
#define GAME_ALT_MAX_MS     600

// --- Mode réflexe (5 boutons enfoncés ensemble) ---
#define REFLEX_ENABLED      1
#define REFLEX_TRIGGER_HOLD_MS 150   // les 5 boutons doivent rester enfoncés ensemble pendant 0,15 s
#define REFLEX_COLORS       {{0, 80, 255}, {0, 255, 40}, {255, 200, 0}, {255, 0, 200}, {255, 255, 255}}   // bleu, vert, jaune, rose, blanc (pas de rouge : c'est le signal)
#define REFLEX_LOBBY_MAX_MS 20000    // si les 5 balles ne sont pas immobiles au bout de 20 s : on arrête
#define REFLEX_STILL_MS     1000     // une balle est "immobile" après 1 s sans bouger
#define REFLEX_WAIT_MIN_MS  1000     // délai aléatoire entre "toutes immobiles" et le flash : de 1 s...
#define REFLEX_WAIT_MAX_MS  5000     // ...à 5 s
#define REFLEX_BLINK_MS     100      // le rouge clignote : 0,1 s allumé, 0,1 s éteint
#define REFLEX_CATCH_MAX_MS 8000     // si personne n'attrape sa balle en 8 s : on arrête
#define REFLEX_RESOLVE_MS   250      // après la première balle attrapée, on attend 0,25 s les autres temps avant de désigner le gagnant
#define REFLEX_RESULT_MS    4500     // V45 : toutes les balles gardent la couleur du plus rapide 4,5 s (V44 : 2 s)
#define REFLEX_LOOP_US      1000     // pendant l'attente et le flash : calcul toutes les 1 ms (flash et détection de la prise précis à 1 ms)
#define REFLEX_ADV_MS       30       // V45 : le maître rafraîchit son annonce (horloge) toutes les 30 ms (V44 : 10 ms, trop de redémarrages de l'annonce)
#define REFLEX_LMIN_MS      2        // retard minimal de la radio (émission -> réception) : le maître en tient compte pour flasher en même temps que les autres. À régler en filmant les 5 balles au ralenti
#define REFLEX_LEVEL_BASE   60       // luminosité de la couleur de la balle
#define REFLEX_LEVEL_FLASH  255      // luminosité du flash rouge et du résultat
#define REFLEX_STILL_GYRO   0.15f    // immobile : rotation < 0,15 rad/s (9 °/s)...
#define REFLEX_STILL_ACC    0.04f    // ...et accélération à 0,04 g de la pesanteur
#define REFLEX_CATCH_GYRO   0.5f     // balle attrapée : rotation > 0,5 rad/s (29 °/s) ou accélération qui change de plus de 0,08 g
#define REFLEX_CATCH_ACC    0.08f
#define REFLEX_FALSE_GYRO   1.2f     // faux départ (avant le flash) : seuils plus hauts (69 °/s, 0,25 g), pour qu'une vibration de la table ne compte pas
#define REFLEX_FALSE_ACC    0.25f
#define SIMON_ENABLED       1      // 1 = jeu du Simon (V40) : 5 boutons TÊTE EN BAS, ou commande M du téléphone
#define SIMON_TRIGGER_HOLD_MS 200  // les 5 boutons (têtes en bas) doivent rester enfoncés ensemble pendant 0,2 s
#define SIMON_COLORS        {{0, 80, 255}, {0, 255, 40}, {255, 200, 0}, {255, 0, 200}, {0, 230, 230}}   // bleu, vert, jaune, rose, cyan (pas de rouge : c'est l'erreur, pas de blanc : c'est le score)
#define SIMON_MAX           40     // longueur maximale de la suite
#define SIMON_LOBBY_MAX_MS  20000  // si les 5 balles ne sont pas immobiles au bout de 20 s : on arrête
#define SIMON_STILL_MS      1000   // une balle est "immobile" après 1 s de calme
#define SIMON_ARM_MS        300    // balle posée : elle est prête à être touchée après 0,3 s de calme
#define SIMON_REL_MS        900    // V45 : une balle soulevée est "reposée" après 0,9 s de calme (V44 : 0,5 s)...
#define SIMON_MINHELD_MS    800    // ...mais jamais avant 0,8 s de prise (elle reste allumée au moins ce temps)
#define SIMON_LIFT_ACC      0.20f  // V45 : il faut SOULEVER la balle : accélération qui change de plus de 0,20 g (V44 : 0,08 g, un effleurement suffisait)...
#define SIMON_LIFT_GYRO     1.0f   // ...ou rotation > 1,0 rad/s...
#define SIMON_LIFT_MS       80     // ...pendant au moins 80 ms de suite
#define SIMON_CHOICE_ON_PUT 1      // V45 : le choix de la balle est validé quand on la REPOSE (soulevée puis posée), pas quand on la touche
#define SIMON_PAUSE_MS      1000   // pause (balles éteintes) avant chaque manche, comptée à partir de la dépose de la dernière balle
#define SIMON_FLASH_MS      300    // flash blanc de toutes les balles au début de la pause : manche réussie
#define SIMON_LIT_MS        1000   // chaque balle de la suite s'allume 1 s
#define SIMON_GAP_MS        300    // balles éteintes entre deux balles de la suite
#define SIMON_DEAD_MS       150    // pas de prise prise en compte pendant les 0,15 s qui suivent le début de la saisie
#define SIMON_INPUT_MS      15000  // V45 : plus de 15 s sans choisir de balle : fin de partie (V44 : 10 s)
#define SIMON_RED_MS        600    // fin de partie : la balle touchée à tort passe 0,6 s au rouge...
#define SIMON_DARK_MS       500    // ...0,5 s éteinte...
#define SIMON_BLINK_MS      300    // ...puis clignote en blanc (0,3 s allumée, 0,3 s éteinte) autant de fois que de manches réussies
#define SIMON_LEVEL_LIT     200    // luminosité des couleurs
#define SIMON_LEVEL_LOBBY   60     // avant le début : une balle pas encore immobile garde sa couleur (faible) ; immobile, elle est éteinte
#define GAME_JOIN_MS        4000   // V42 : 4 s après le lancement d'un jeu, les 4 autres balles doivent avoir répondu, sinon la partie est annulée
#define REFLEX_ID_MS        3500   // V45 : réflexe : chaque balle s'allume de SA couleur pendant au moins 3,5 s (pour que chacun repère la sienne)
#define REFLEX_ID_LEVEL     170    // V45 : luminosité de ces couleurs d'identification
#define REFLEX_PRE_FLASHES  3      // V45 : puis 3 flashs rouges rapides, toutes les balles ensemble : le jeu commence
#define REFLEX_PRE_FLASH_MS 150    // V45 : 0,15 s allumé, 0,15 s éteint
#define REFLEX_PRE_MS       1000   // V45 : le flash de départ n'arrive jamais avant 1 s après les 3 flashs (l'attente aléatoire s'y ajoute)
#define REFLEX_START_BLINKS 4      // (V42 : ancien signal de début, plus utilisé depuis V45)...
#define REFLEX_START_BLINK_MS 250  // ...0,25 s allumé, 0,25 s éteint
// --- Pilotage par téléphone (page web, Chrome Android) ---
#define PHONE_ENABLED       1      // 0 = pas de service Bluetooth connectable (balles uniquement synchronisées entre elles)
#define PHONE_PEER_MS       4000   // une balle entendue depuis moins de 4 s est "présente" dans la liste du téléphone
#define PHONE_GAME_PEER_MS  5000   // V45 : ...et depuis moins de 5 s pour lancer un jeu (V44 : 1,5 s, trop court quand le téléphone occupe la radio : « pas toutes les balles »)
#define PHONE_LINE_MS       120    // UNE ligne d'état toutes les 120 ms, à tour de rôle (la pile Bluetooth perd les rafales de plus de 3)
#define PHONE_ORDER_GAP_MS  450    // entre deux ordres adressés successivement à des balles (réglage, repérage, rejoindre)
#define BOLAS_ACK_MS        200    // une balle qui reçoit l'ordre bolas change de groupe 0,2 s après (le temps d'être entendue)
#define BOLAS_WAIT_MS       1500   // l'arbitre attend au plus 1,5 s l'accusé de réception de l'autre balle...
#define BOLAS_RETRY_MS      450    // ...et répète l'ordre toutes les 0,45 s...
#define BOLAS_RETRIES       2      // ...2 fois au plus
#define GAME_LEVEL_LOBBY    130    // 6-7 : luminosité des couleurs d'équipe avant le départ (bien visibles)
#define PHONE_CONN_MIN      80     // intervalle de connexion demandé : 100 à 200 ms (unité 1,25 ms) : laisse la radio à la synchro
#define PHONE_CONN_MAX      160
#define SYNC_TX_DBM         4      // puissance d'émission (dBm) : 4 = marge pour une balle qui reçoit mal (0 = quelques mètres)
#define SYNC_RELAY_ADV_MS   30     // une balle qui RELAIE un réglage reçu annonce toutes les 30 ms...
#define SYNC_RELAY_MS       600    // ...pendant 0,6 s (la balle qui a changé, elle, reste à 20 ms pendant 1 s)
#define SYNC_DUP_MS         60     // même annonce du même émetteur reçue dans les 60 ms : ignorée (allège la balle)
#define SYNC_WATCHDOG_MS    1000   // aucune annonce reçue depuis 1 s : l'écoute est relancée (inoffensif si aucune autre balle ; V40 : 3 s, trop long : la balle ne suivait plus pendant ~3 s)
#define SYNC_LOG            1      // 1 = journal des derniers événements (lettre  l  sur le port série), 32 entrées

// --- Divers ---
#define USE_HW_SPI        1        // 1 = SPI matériel (D10 = MOSI, D8 = SCK) : bande mise à jour ~10x plus vite ;
                                   // 0 = SPI logiciel (si les LED ne s'allument plus avec 1)
#define LOW_BATT_V        3.30f    // deep sleep automatique sous cette tension (mesurée LED allumées)
#define BATT_SHOW_MS      500      // durée de l'indication de batterie au démarrage (0 = désactivée)
#define LONG_PRESS_MS     1200
#define DEBOUNCE_MS       30
#define VBAT_CAL          1.0f     // même valeur que dans balle_test.ino
#define VBAT_DISABLE_IN_SLEEP 0
#define USE_FLASH_DPD     1
#define DEBUG_SERIAL      1        // infos sur le moniteur série si un PC est connecté
// ==================================================================

#define BTN_PIN         D1
#define TPS_ON_PIN      D7
#define STRIP_DATA_PIN  D10
#define STRIP_CLK_PIN   D8

#if NUM_LEDS != 26
  #error "Ce sketch suppose 26 LED (3 bandes + 3 LED d'extremite)"
#endif

#if USE_FLASH_DPD && defined(EXTERNAL_FLASH_USE_QSPI)
  #include "SdFat.h"
  #include "Adafruit_SPIFlash.h"
  Adafruit_FlashTransport_QSPI flashTransport;
  Adafruit_SPIFlash flash(&flashTransport);
  #define HAVE_FLASH_DPD 1
#endif

#ifndef PIN_VBAT
  #define PIN_VBAT 32
#endif
#ifndef VBAT_ENABLE
  #ifdef PIN_VBAT_ENABLE
    #define VBAT_ENABLE PIN_VBAT_ENABLE
  #else
    #define VBAT_ENABLE 14
  #endif
#endif

const uint32_t GPIO_BTN     = NRF_GPIO_PIN_MAP(0, 3);   // D1 = P0.03
const uint32_t GPIO_IMU_PWR = NRF_GPIO_PIN_MAP(1, 8);   // alimentation de l'IMU = P1.08
const uint32_t GPIO_CHG     = NRF_GPIO_PIN_MAP(0, 17);  // CHG du chargeur BQ25101 : LOW = en charge
const uint32_t GPIO_HICHG   = NRF_GPIO_PIN_MAP(0, 13);  // courant de charge : LOW = 100 mA

#if CHARGE_MODE_ENABLED && BUILD_MODE == 0
  #define CHARGE_ACTIVE 1
#else
  #define CHARGE_ACTIVE 0
#endif
#if SYNC_ENABLED && BUILD_MODE == 0
  #define SYNC_ACTIVE 1
#else
  #define SYNC_ACTIVE 0
#endif
#if GESTURE_ENABLED && SYNC_ACTIVE
  #define GESTURE_ACTIVE 1
#else
  #define GESTURE_ACTIVE 0
#endif
#if GAME_ENABLED && SYNC_ACTIVE
  #define GAME_ACTIVE 1
#else
  #define GAME_ACTIVE 0
#endif
#if REFLEX_ENABLED && GAME_ACTIVE
  #define REFLEX_ACTIVE 1
#else
  #define REFLEX_ACTIVE 0
#endif
#if SIMON_ENABLED && GAME_ACTIVE
  #define SIMON_ACTIVE 1
#else
  #define SIMON_ACTIVE 0
#endif
#if BOLAS_ENABLED && GESTURE_ACTIVE
  #define BOLAS_ACTIVE 1
#else
  #define BOLAS_ACTIVE 0
#endif
#if CHARGE_SYNC && SYNC_ACTIVE && CHARGE_ACTIVE
  #define CHARGE_SYNC_ACTIVE 1
#else
  #define CHARGE_SYNC_ACTIVE 0
#endif
#if PHONE_ENABLED && SYNC_ACTIVE
  #define PHONE_ACTIVE 1
#else
  #define PHONE_ACTIVE 0
#endif
#if PHONE_ACTIVE
  #define BOLAS_PHONE_LINKED (phoneConn)
#else
  #define BOLAS_PHONE_LINKED (false)
#endif
const float DEG2RAD = 0.017453292f;

// ============================ BANDE LED ============================
#if USE_HW_SPI
Adafruit_DotStar strip(NUM_LEDS, STRIP_ORDER);                              // SPI matériel
#else
Adafruit_DotStar strip(NUM_LEDS, STRIP_DATA_PIN, STRIP_CLK_PIN, STRIP_ORDER);   // SPI logiciel
#endif
bool ledsPowered = false;
uint8_t stripLevel = BRIGHTNESS;                 // luminosité globale courante de la bande

void setStripLevel(uint8_t l) {
  if (l != stripLevel) { stripLevel = l; strip.setBrightness(l); }
}

void stripShow() {
  if (ledsPowered) strip.show();   // jamais d'envoi quand le TPS est coupé
}

void fillAll(uint8_t r, uint8_t g, uint8_t b) {
  for (int i = 0; i < NUM_LEDS; i++) strip.setPixelColor(i, r, g, b);
}

void ledsPower(bool on) {
  if (on == ledsPowered) return;
  if (on) {
    digitalWrite(TPS_ON_PIN, HIGH);
    delay(10);
    strip.begin();
    ledsPowered = true;
    stripShow();
  } else {
    strip.clear();
    strip.show();
    ledsPowered = false;
#if USE_HW_SPI
    SPI.end();                       // rend D8/D10 aux GPIO avant de les mettre à LOW
#endif
    pinMode(STRIP_DATA_PIN, OUTPUT);
    pinMode(STRIP_CLK_PIN, OUTPUT);
    digitalWrite(STRIP_DATA_PIN, LOW);
    digitalWrite(STRIP_CLK_PIN, LOW);
    digitalWrite(TPS_ON_PIN, LOW);
  }
}

// ============================ IMU (LSM6DS3TR-C) ============================
const uint8_t IMU_ADDR = 0x6A;
bool imuOk = false;
float gyroBias[3] = {0, 0, 0};          // dps, repère du capteur

void imuPower(bool on) {
  nrf_gpio_cfg(GPIO_IMU_PWR, NRF_GPIO_PIN_DIR_OUTPUT, NRF_GPIO_PIN_INPUT_DISCONNECT,
               NRF_GPIO_PIN_NOPULL, NRF_GPIO_PIN_S0H1, NRF_GPIO_PIN_NOSENSE);
  nrf_gpio_pin_write(GPIO_IMU_PWR, on ? 1 : 0);
}

bool imuWrite(uint8_t reg, uint8_t val) {
  Wire1.beginTransmission(IMU_ADDR);
  Wire1.write(reg);
  Wire1.write(val);
  return Wire1.endTransmission() == 0;
}

bool imuRead(uint8_t reg, uint8_t *buf, uint8_t n) {
  Wire1.beginTransmission(IMU_ADDR);
  Wire1.write(reg);
  if (Wire1.endTransmission(false) != 0) return false;
  if (Wire1.requestFrom(IMU_ADDR, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) buf[i] = Wire1.read();
  return true;
}

bool imuInit() {
  imuPower(true);
  delay(50);
  Wire1.begin();
  Wire1.setClock(400000);
  uint8_t who = 0;
  if (!imuRead(0x0F, &who, 1) || who != 0x6A) {
    if (Serial) Serial.println("IMU : absent ou WHO_AM_I inattendu");
    return false;
  }
  imuWrite(0x12, 0x01);             // reset logiciel
  delay(20);
  imuWrite(0x12, 0x44);             // BDU + auto-incrément
  imuWrite(0x10, 0x64);             // accéléromètre 416 Hz, +-16 g (les lancers fermes dépassent 8 g)
  imuWrite(0x11, 0x6C);             // gyroscope 416 Hz, +-2000 dps
  delay(100);
  return true;
}

// Lit gyroscope (dps) et accéléromètre (g) d'un coup, dans le repère du capteur
bool imuReadAll(float w[3], float a[3]) {
  uint8_t b[12];
  if (!imuRead(0x22, b, 12)) return false;
  for (int k = 0; k < 3; k++) {
    w[k] = (int16_t)(b[2 * k] | (b[2 * k + 1] << 8)) * 0.070f;            // 70 mdps/LSB
    a[k] = (int16_t)(b[6 + 2 * k] | (b[7 + 2 * k] << 8)) * 0.000488f;     // 0,488 mg/LSB à +-16 g
  }
  return true;
}

void imuSleep() {
  if (imuOk) {
    imuWrite(0x10, 0x00);
    imuWrite(0x11, 0x00);
  }
  Wire1.end();
  imuPower(false);
}

// Biais du gyroscope : balle immobile ~0,5 s. Refusé si la balle bouge.
void calibrateGyro() {
  float s[3] = {0, 0, 0}, mn[3] = {1e9f, 1e9f, 1e9f}, mx[3] = {-1e9f, -1e9f, -1e9f};
  int n = 0;
  for (int i = 0; i < 100; i++) {
    float w[3], a[3];
    if (imuReadAll(w, a)) {
      for (int k = 0; k < 3; k++) {
        s[k] += w[k];
        if (w[k] < mn[k]) mn[k] = w[k];
        if (w[k] > mx[k]) mx[k] = w[k];
      }
      n++;
    }
    delay(4);
  }
  bool ok = n > 60;
  for (int k = 0; k < 3; k++) if (mx[k] - mn[k] > 10.0f) ok = false;
  if (ok) for (int k = 0; k < 3; k++) gyroBias[k] = s[k] / n;
  if (Serial) {
    if (ok) {
      Serial.print("Biais gyro (dps) : ");
      Serial.print(gyroBias[0], 2); Serial.print("  ");
      Serial.print(gyroBias[1], 2); Serial.print("  ");
      Serial.println(gyroBias[2], 2);
    } else {
      Serial.println("Balle en mouvement au demarrage : biais gyro non calibre (reglage automatique ensuite)");
    }
  }
}

// ============================ BATTERIE ============================
// Niveau de charge approximatif d'un Li-ion au repos (courbe typique, à affiner)
float batteryPercent(float v);

float readBattery() {
  analogReadResolution(12);
  analogReference(AR_INTERNAL_3_0);
  digitalWrite(VBAT_ENABLE, LOW);
  delay(5);
  uint32_t acc = 0;
  for (int i = 0; i < 8; i++) { acc += analogRead(PIN_VBAT); delay(2); }
  float vpin = (acc / 8.0f) * 3.0f / 4095.0f;
  return vpin * (1510.0f / 510.0f) * VBAT_CAL;
}

float batteryPercent(float v) {
  static const float V[9] = {3.30f, 3.50f, 3.60f, 3.70f, 3.80f, 3.90f, 4.00f, 4.10f, 4.20f};
  static const float P[9] = {0, 10, 20, 35, 50, 65, 78, 90, 100};
  if (v <= V[0]) return 0;
  for (int i = 0; i < 8; i++)
    if (v < V[i + 1]) return P[i] + (P[i + 1] - P[i]) * (v - V[i]) / (V[i + 1] - V[i]);
  return 100;
}

// V45 : niveau de batterie annoncé aux autres balles et au téléphone. Octet = pourcentage (0..100, 127 = inconnu) + 0x80 si la balle est sur USB (en charge ou pleine).
// En fonctionnement, la mesure se fait LED allumées (la tension s'affaisse sous la charge) : on garde la meilleure des 6 dernières mesures (~1 min) ; au démarrage et en charge, la mesure est faite LED éteintes.
uint8_t battPct = 127;
bool battUsb = false;
float battHist[6];
uint8_t battHN = 0, battHI = 0;
void battUpdate(float v, bool lit) {
  if (v < 2.0f) return;
  if (!lit) { for (int i = 0; i < 6; i++) battHist[i] = v; battHN = 6; }
  else { battHist[battHI] = v; battHI = (uint8_t)((battHI + 1) % 6); if (battHN < 6) battHN++; }
  float m = 0;
  for (int i = 0; i < battHN; i++) if (battHist[i] > m) m = battHist[i];
  battPct = (uint8_t)(batteryPercent(m) + 0.5f);
  if (battPct > 100) battPct = 100;
}
uint8_t advBatt = 0xFF; uint32_t advBattMs = 0;      // octet batterie de la dernière annonce de jonglage ; instant de la dernière relance pour cause de batterie
static inline uint8_t battByte() { return (uint8_t)(((battPct > 100) ? 127 : battPct) | (battUsb ? 0x80 : 0)); }

// Un câble USB (VBUS) est-il branché ? (fonctionne aussi avec un simple chargeur)
bool usbPowered() {
  uint8_t sd = 0;
  sd_softdevice_is_enabled(&sd);
  if (sd) {
    uint32_t st = 0;
    if (sd_power_usbregstatus_get(&st) != 0) return false;
    return (st & POWER_USBREGSTATUS_VBUSDETECT_Msk) != 0;
  }
  return (NRF_POWER->USBREGSTATUS & POWER_USBREGSTATUS_VBUSDETECT_Msk) != 0;
}
bool usbWasPresent = false;

// ============================ MATHS 3D ============================
float M[3][3] = IMU_TO_BALL;             // repère balle = M * repère capteur
int faceBSign = FACE_B_SIGN;

static inline float dot3(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static inline float norm3(const float *a) { return sqrtf(dot3(a, a)); }
static void normalize3(float *a) {
  float n = norm3(a);
  if (n > 1e-6f) { a[0] /= n; a[1] /= n; a[2] /= n; }
}
static void cross3(const float *a, const float *b, float *c) {
  c[0] = a[1] * b[2] - a[2] * b[1];
  c[1] = a[2] * b[0] - a[0] * b[2];
  c[2] = a[0] * b[1] - a[1] * b[0];
}
static void mulM(const float v[3], float out[3]) {
  for (int i = 0; i < 3; i++) out[i] = M[i][0] * v[0] + M[i][1] * v[1] + M[i][2] * v[2];
}

// ============================ GÉOMÉTRIE DES LED ============================
/*
  Repère de la balle (le même que celui de la calibration) :
   - Y = axe du prisme, orienté vers l'extrémité HAUTE (côté des LED 1, 9, 17)
   - X = direction vers laquelle regarde la bande A (LED 1..8)
   - Z = X x Y
  Les 3 bandes sont à 0°, +-120°, -+120° autour de Y.

  Numérotation supposée :
    1..8   bande A (face X)      9..16  bande B      19..25  bande C (7 LED)
    17, 18, 26 : LED d'extrémité (côté donné par CAP_SIDE)
*/
float ledDir[NUM_LEDS][3];     // direction (unitaire) de la zone de coque éclairée par la LED
float ledGain[NUM_LEDS];       // gain de luminosité 0..1
float ledGainMax = 1.0f;       // plus grand gain (pour normaliser le strobe)

void buildGeometry() {
  float faceAngle[3] = {0.0f, 120.0f * faceBSign, -120.0f * faceBSign};
  float raw[NUM_LEDS], rawMax = 0;
  const float R = BALL_R_MM;

  for (int i = 0; i < NUM_LEDS; i++) {
    int led = i + 1;
    float p[3], n[3];
    if (led == 17 || led == 18 || led == 26) {
      int c = (led == 17) ? 0 : (led == 18 ? 1 : 2);
      n[0] = 0; n[1] = (float)CAP_SIDE[c]; n[2] = 0;
      p[0] = 0; p[1] = CAP_SIDE[c] * END_Y_MM; p[2] = 0;
    } else {
      int face, k, cnt;
      if (led <= 8)       { face = 0; k = led - 1;  cnt = 8; }
      else if (led <= 16) { face = 1; k = led - 9;  cnt = 8; }
      else                { face = 2; k = led - 19; cnt = 7; }
      if (!STRIP_TOP_FIRST[face]) k = cnt - 1 - k;
      float y = ((cnt - 1) * 0.5f - k) * LED_PITCH_MM;
      float phi = faceAngle[face] * DEG2RAD;
      n[0] = cosf(phi); n[1] = 0; n[2] = sinf(phi);
      p[0] = FACE_R_MM * n[0]; p[1] = y; p[2] = FACE_R_MM * n[2];
    }
    // Point d'impact du rayon (p + t.n) sur la sphère de rayon R
    float pn = dot3(p, n), pp = dot3(p, p);
    float disc = pn * pn - pp + R * R;
    if (disc < 0) disc = 0;
    float t = -pn + sqrtf(disc);
    float h[3] = {p[0] + t * n[0], p[1] + t * n[1], p[2] + t * n[2]};
    normalize3(h);
    ledDir[i][0] = h[0]; ledDir[i][1] = h[1]; ledDir[i][2] = h[2];
    float cosT = dot3(n, h);                 // incidence sur la coque
    if (cosT < 0.2f) cosT = 0.2f;
    raw[i] = t * t / cosT;                   // intensité nécessaire pour un éclairement égal
    if (raw[i] > rawMax) rawMax = raw[i];
  }
  for (int i = 0; i < NUM_LEDS; i++) {
    float g = powf(raw[i] / rawMax, COMP_STRENGTH);
    if (g < MIN_GAIN) g = MIN_GAIN;
    g *= GLOBAL_GAIN;
    int led = i + 1;
    if (led == 17 || led == 18 || led == 26) g *= CAP_BOOST;
    g *= LED_TRIM[i];
    ledGain[i] = g > 1.0f ? 1.0f : g;
  }
  ledGainMax = 0.01f;
  for (int i = 0; i < NUM_LEDS; i++) if (ledGain[i] > ledGainMax) ledGainMax = ledGain[i];
  if (Serial) {
    Serial.println("LED : direction eclairee (x y z) et gain");
    for (int i = 0; i < NUM_LEDS; i++) {
      Serial.print("  LED "); Serial.print(i + 1); Serial.print(" : ");
      Serial.print(ledDir[i][0], 2); Serial.print(" ");
      Serial.print(ledDir[i][1], 2); Serial.print(" ");
      Serial.print(ledDir[i][2], 2); Serial.print("   gain ");
      Serial.println(ledGain[i], 2);
    }
  }
}

// ============================ ORIENTATION ============================
float up[3] = {0, 1, 0};        // vecteur "haut" exprimé dans le repère de la balle
float windV[3] = {0, 0, 0};     // vitesse estimée (m/s) dans le repère de la balle : tourne avec elle (animation flamme)
float flameFwd[3] = {1, 0, 0};  // axe horizontal fixe dans le monde (repère balle), pour mapper devant/derrière et droite/gauche

void initUpFromAccel() {
  float s[3] = {0, 0, 0};
  int n = 0;
  for (int i = 0; i < 20; i++) {
    float w[3], a[3];
    if (imuReadAll(w, a)) { for (int k = 0; k < 3; k++) s[k] += a[k]; n++; }
    delay(4);
  }
  if (!n) return;
  for (int k = 0; k < 3; k++) s[k] /= n;
  float b[3];
  mulM(s, b);
  float m = norm3(b);
  if (m > 0.7f && m < 1.3f) { up[0] = b[0] / m; up[1] = b[1] / m; up[2] = b[2] / m; }
}

float dbgAm = 0, dbgW = 0, dbgK = 0;
float gAb[3] = {0, 1, 0};       // dernière accélération (g) dans le repère de la balle
float gWb[3] = {0, 0, 0};       // dernière vitesse de rotation (rad/s) dans le repère de la balle
bool gClip = false;             // l'accéléromètre est (presque) saturé : ses mesures ne sont plus fiables

void orientationStep(const float wSensor[3], const float aSensor[3], float dt) {
  float wb[3], ab[3];
  mulM(wSensor, wb);
  mulM(aSensor, ab);
  gAb[0] = ab[0]; gAb[1] = ab[1]; gAb[2] = ab[2];
  for (int k = 0; k < 3; k++) { wb[k] *= GYRO_SIGN * DEG2RAD; gWb[k] = wb[k]; }      // rad/s
  gClip = fmaxf(fabsf(aSensor[0]), fmaxf(fabsf(aSensor[1]), fabsf(aSensor[2]))) > BOLAS_CLIP_G;
  float wm = norm3(wb);                                           // rad/s

  // 1) gyroscope : le "haut" fixe dans le monde tourne à -w dans le repère de la balle
  float theta = wm * dt;
  if (theta > 1e-6f) {
    float ax[3] = {wb[0] / wm, wb[1] / wm, wb[2] / wm};
    float c = cosf(theta), s = sinf(theta);
    float cr[3];
    cross3(ax, up, cr);
    float ad = dot3(ax, up);
    float u2[3];
    for (int k = 0; k < 3; k++) u2[k] = up[k] * c - cr[k] * s + ax[k] * ad * (1.0f - c);
    up[0] = u2[0]; up[1] = u2[1]; up[2] = u2[2];
    normalize3(up);
    float *vecs[2] = {windV, flameFwd};                             // la vitesse estimée et l'axe horizontal tournent de la même façon
    for (int q = 0; q < 2; q++) {
      float *vv = vecs[q];
      float crw[3], w2[3];
      cross3(ax, vv, crw);
      float adw = dot3(ax, vv);
      for (int k = 0; k < 3; k++) w2[k] = vv[k] * c - crw[k] * s + ax[k] * adw * (1.0f - c);
      vv[0] = w2[0]; vv[1] = w2[1]; vv[2] = w2[2];
    }
  }

  // 2) accéléromètre : recalage lent, seulement si |a| ~ 1 g
  float am = norm3(ab);
  dbgAm = am;
  dbgW = wm / DEG2RAD;
#if ACC_CORRECTION
  if (am > 0.2f) {
    float wgt = 1.0f - fabsf(am - 1.0f) / ACC_GATE_G;
    if (wgt < 0) wgt = 0;
    float r = (wm / DEG2RAD) / SPIN_REF_DPS;
    float k = (dt / ACC_TAU_S) * wgt / (1.0f + r * r);
    if (k > 0.2f) k = 0.2f;
    dbgK = k;
    if (k > 0) {
      float am_hat[3] = {ab[0] / am, ab[1] / am, ab[2] / am};
      for (int j = 0; j < 3; j++) up[j] += k * (am_hat[j] - up[j]);
      if (norm3(up) < 1e-3f) { up[0] = am_hat[0]; up[1] = am_hat[1]; up[2] = am_hat[2]; }
      normalize3(up);
    }
  } else dbgK = 0;
#endif
}

// ============================ AFFICHAGE ============================
void hsvToRgb(float h, float &r, float &g, float &b);   // définie plus bas

// ============================ ANIMATIONS DE JONGLE ============================
enum { ANIM_HANDAIR = 0, ANIM_CATCH = 1, ANIM_GRAVITY = 2, ANIM_STROBE = 3, ANIM_FLAME = 4, ANIM_APEX = 5, ANIM_SPEED = 6, ANIM_PARABOLA = 7, ANIM_SOLID = 8, ANIM_HEIGHT = 9, ANIM_SYNCCOL = 10, ANIM_FLASHES = 11, ANIM_RAINBOW = 12 };
const char *ANIM_NAME[13] = {"main/air", "reception", "gravite", "strobe", "flamme", "sommet", "vitesse", "parabole", "couleur fixe", "hauteur", "synchro", "flashs", "arc-en-ciel"};
const uint8_t ANIM_ORDER[] = {         // ordre des animations (les modes en pause sont retirés)
  ANIM_HANDAIR, ANIM_CATCH, ANIM_PARABOLA, ANIM_FLAME, ANIM_STROBE,
#if ENABLE_ANIM_APEX
  ANIM_APEX,
#endif
#if ENABLE_ANIM_SPEED
  ANIM_SPEED,
#endif
  ANIM_SOLID,                          // couleur unie
  ANIM_GRAVITY,                        // gravité-liquide (7e)
#if ENABLE_ANIM_HEIGHT
  ANIM_HEIGHT,                         // V43 : couleur en l'air selon la hauteur du lancer
#endif
#if ENABLE_ANIM_SYNCCOL
  ANIM_SYNCCOL,                        // V44 : toutes les balles changent de couleur à chaque réception
#endif
#if ENABLE_ANIM_FLASHES
  ANIM_FLASHES,                        // V45 : flashs au lancer, au sommet et à la réception
#endif
#if ENABLE_ANIM_RAINBOW
  ANIM_RAINBOW,                        // V46 : tout à la fin : éteinte dans la main, arc-en-ciel en l'air
#endif
};
const uint8_t ANIM_COUNT = sizeof(ANIM_ORDER);
static inline uint8_t animCount() { return bolasOn ? (uint8_t)BOLAS_ANIMS : ANIM_COUNT; }   // nombre d'animations du mode en cours
uint8_t animPos = 0;                   // position dans la liste (0 = animation 1)
uint8_t anim = ANIM_HANDAIR;           // animation courante

const float G_MS2 = 9.80665f;

// --- suivi du vol (animation 2)
enum { FS_HOLD = 0, FS_FLIGHT = 1 };
uint8_t fstate = FS_HOLD;
float vz = 0;                         // vitesse verticale estimée (m/s), + = vers le haut
float ffTime = 0, endTime = 0, stillTime = 0, tFlight = 0;
float flightVz0 = 0;                  // vitesse verticale au moment où le lancer est détecté
uint32_t apexAtMs = 0;
bool apexPending = false;
float flightHist = 0;                 // durée du dernier vol valide (s)
bool haveHist = false;

// --- couleur (animation 2)
float hueFrom = 0, hueTarget = 0, hueShown = 0;
uint32_t fadeT0 = 0;
bool fading = false, needShow = true;

// --- couleur unie avec fondu court (animations 3 et 4)
float solidFrom[3] = {0, 0, 0}, solidTarget[3] = {0, 0, 0}, solidShown[3] = {0, 0, 0};
uint32_t solidT0 = 0;
bool solidFading = false, solidInit = false;
float throwSpeed = 0;                 // vitesse verticale estimée au lâcher (m/s), animation VITESSE
float heightM = 0;                    // V43 : hauteur estimée du lancer (m), animation HAUTEUR
uint8_t heightCls = 0;                // V43 : 0 = ~50 cm, 1 = ~70 cm, 2 = ~1 m
float flightApexT = 0;                // temps estimé du lâcher au sommet (s), 0 = pas de sommet prévu (animation PARABOLE)
float zeroAfter = 0;                  // délai restant avant la remise à zéro de la vitesse après une réception
float strobeHue = 0;                  // teinte courante des flashs (animation 5)
uint8_t strobeTick = 0;               // calculs écoulés depuis le dernier flash (V41 : un flash tous les STROBE_EVERY calculs)
bool strobeWasFlight = false;
bool gravInv = false, gravApexDone = false;   // gravité : couleurs inversées ? (change à chaque sommet) ; sommet déjà traité pendant ce vol ?
bool strobeApexDone = false;         // le flash du sommet a-t-il déjà eu lieu pendant ce vol ?
float strobeApexLeft = 0;            // durée restante du flash du sommet (s)
bool catchEvent = false;              // une réception vient d'avoir lieu (animation 4)
uint8_t kKickLeft = 0;                // relances rapides restantes
uint32_t kKickAt = 0;
uint8_t kCtr = 0, kIdx = 0;           // V44 effet Synchro : compteur d'événements (réceptions du groupe) et indice de couleur courant (0..4)
bool kSeen = false;                   // un compteur du groupe a déjà été entendu (le premier est adopté tel quel)
uint8_t altIdx = 0;                   // couleur courante de l'animation 4

// ----------------------------- FLAMME -----------------------------
uint32_t rngState = 2463534242u;
static inline uint32_t xrand() { uint32_t x = rngState; x ^= x << 13; x ^= x >> 17; x ^= x << 5; rngState = x; return x; }
static inline float rand01() { return (xrand() & 0xFFFFFF) * (1.0f / 16777216.0f); }
static inline float hash01(uint32_t x) {
  x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
  return (x & 0xFFFFFF) * (1.0f / 16777216.0f);
}
static float vnoise(float x, uint32_t lane) {          // bruit de valeur 1D lisse, 0..1, une ligne de bruit par "lane"
  float fl = floorf(x);
  float f = x - fl;
  uint32_t xi = (uint32_t)(int32_t)fl;
  float u = f * f * (3.0f - 2.0f * f);
  float a = hash01(xi * 0x9E3779B1U + lane * 0x85EBCA6BU);
  float b = hash01((xi + 1) * 0x9E3779B1U + lane * 0x85EBCA6BU);
  return a + (b - a) * u;
}
static inline uint8_t dith(float v) {                  // arrondi aléatoire : lisse les dégradés à faible luminosité
  if (v < 0) v = 0;
  if (v > 255) v = 255;
  return (uint8_t)(v + rand01());
}

static float vnoise3(float x, float y, float z, uint32_t seed) {   // bruit de valeur 3D lisse, 0..1
  float fx = floorf(x), fy = floorf(y), fz = floorf(z);
  float tx = x - fx, ty = y - fy, tz = z - fz;
  tx = tx * tx * (3.0f - 2.0f * tx);
  ty = ty * ty * (3.0f - 2.0f * ty);
  tz = tz * tz * (3.0f - 2.0f * tz);
  uint32_t ix = (uint32_t)(int32_t)fx, iy = (uint32_t)(int32_t)fy, iz = (uint32_t)(int32_t)fz;
  uint32_t sd = seed * 0x9E3779B1U;
  float c[2][2][2];
  for (uint32_t i = 0; i < 2; i++)
    for (uint32_t j = 0; j < 2; j++)
      for (uint32_t k = 0; k < 2; k++)
        c[i][j][k] = hash01(((ix + i) * 73856093U) ^ ((iy + j) * 19349663U) ^ ((iz + k) * 83492791U) ^ sd);
  float a00 = c[0][0][0] + (c[0][0][1] - c[0][0][0]) * tz;
  float a01 = c[0][1][0] + (c[0][1][1] - c[0][1][0]) * tz;
  float a10 = c[1][0][0] + (c[1][0][1] - c[1][0][0]) * tz;
  float a11 = c[1][1][0] + (c[1][1][1] - c[1][1][0]) * tz;
  float b0 = a00 + (a01 - a00) * ty;
  float b1 = a10 + (a11 - a10) * ty;
  return b0 + (b1 - b0) * tx;
}
static float fbm3(float x, float y, float z, uint32_t seed) {       // 2 octaves
  return 0.62f * vnoise3(x, y, z, seed) + 0.38f * vnoise3(x * 2.03f + 7.1f, y * 2.03f + 3.3f, z * 2.03f + 1.7f, seed + 5);
}
static inline float smooth01(float x) {                 // 0..1 -> 0..1 en S
  if (x < 0) x = 0;
  if (x > 1) x = 1;
  return x * x * (3.0f - 2.0f * x);
}

float flameHeat[NUM_LEDS];
float flameFF = 0, flameLaunchCool = 0;                // chute libre détectée depuis (s) ; délai avant un nouveau flash de lancer
bool flameAirborne = false;                           // la balle est en l'air (détection directe de la chute libre)
float flameAirT = 0, flameFlash = 0;                  // temps passé en chute libre ; durée restante du flash
float flameAng = 0, flameRise = 0, flameAgit = 0, flameBoost = 0, flameB = 1.0f, flameImpactCool = 0, flameStill = 0;
uint32_t flameLastMs = 0;
bool flameSnap = true;                                 // première image : on affiche directement la flamme, sans montée en chaleur

// Rend un axe horizontal perpendiculaire à "haut" (il reste fixe dans le monde : le gyroscope le fait tourner avec la balle)
void flameFwdFix() {
  float dd = dot3(flameFwd, up);
  float p[3] = {flameFwd[0] - up[0] * dd, flameFwd[1] - up[1] * dd, flameFwd[2] - up[2] * dd};
  float n = norm3(p);
  if (n < 0.2f) {                                      // dégénéré : on repart d'un axe de la balle
    float a[3] = {1, 0, 0};
    if (fabsf(up[0]) > 0.8f) { a[0] = 0; a[2] = 1; }
    dd = dot3(a, up);
    for (int k = 0; k < 3; k++) p[k] = a[k] - up[k] * dd;
    n = norm3(p);
  }
  for (int k = 0; k < 3; k++) flameFwd[k] = p[k] / n;
}

float flameT = 0;                                      // temps (s) qui fait avancer le scintillement
static inline float flameSparkOf(int i, float y01) {   // V37 : petit scintillement rapide, propre à chaque LED (plus marqué vers le haut de la flamme)
  return FLAME_SPARK * 2.0f * (vnoise(flameT * FLAME_SPARK_HZ, 60 + (uint32_t)i) - 0.5f) * (0.35f + 0.65f * y01);
}
void flameReset() {
  for (int i = 0; i < NUM_LEDS; i++) flameHeat[i] = 0.3f;
  windV[0] = windV[1] = windV[2] = 0;
  flameAng = flameRise = 0;
  flameAgit = flameBoost = flameImpactCool = flameStill = 0;
  flameAirT = flameFlash = 0;
  flameFF = flameLaunchCool = 0; flameAirborne = false;
  flameB = 1.0f; flameLastMs = 0; flameSnap = true;
  flameFwdFix();
  rngState ^= (micros() | 1u);
  if (!rngState) rngState = 1;
}

void flamePalette(float h, float &r, float &g, float &b) {   // chaleur 0..1 -> couleur 0..255
  const uint8_t (*P)[3] = PAL[palIdx].flame;
  if (h < 0) h = 0;
  if (h > 1) h = 1;
  int i = 0;
  while (i < 5 && h > FLAME_STOPS[i + 1]) i++;
  float f = (h - FLAME_STOPS[i]) / (FLAME_STOPS[i + 1] - FLAME_STOPS[i]);
  r = P[i][0] + ((float)P[i + 1][0] - P[i][0]) * f;
  g = P[i][1] + ((float)P[i + 1][1] - P[i][1]) * f;
  b = P[i][2] + ((float)P[i + 1][2] - P[i][2]) * f;
}

// Appelé à chaque lecture de l'IMU (250 Hz) : force apparente, vent, agitation, chocs.
void flameMotionStep(float dt) {
  // force apparente : ~1 g posée ou portée, ~0 en chute libre (là, plus de "haut" : boule de feu)
  float wr = dbgW * DEG2RAD;
  float spin = wr * wr * IMU_RADIUS_M / G_MS2;         // force centrifuge vue par l'IMU décentré
  float am = dbgAm - fminf(0.5f, spin);
  if (am < 0) am = 0;
  if (am > 1.0f) am = 1.0f;
  float kb = dt / FLAME_B_TAU_S;
  if (kb > 1) kb = 1;
  flameB += (am - flameB) * kb;

  // "vent" : vitesse estimée par intégration de l'accélération linéaire, qui s'oublie vite
  float f[3] = {gAb[0], gAb[1], gAb[2]};
  float fm = norm3(f);
  if (fm > 4.0f) { float k = 4.0f / fm; f[0] *= k; f[1] *= k; f[2] *= k; }
  float leak = 1.0f - dt / FLAME_WIND_TAU_S;
  if (leak < 0) leak = 0;
  for (int j = 0; j < 3; j++) windV[j] = windV[j] * leak + (f[j] - up[j]) * G_MS2 * dt;
  float wm = norm3(windV);
  if (wm > 10.0f) { for (int j = 0; j < 3; j++) windV[j] *= 10.0f / wm; }
  float dev = fabsf(dbgAm - 1.0f);
  flameStill = (dev < 0.05f && dbgW < 20.0f) ? flameStill + dt : 0;
  if (flameStill > 0.3f) windV[0] = windV[1] = windV[2] = 0;

  // agitation : monte vite quand on secoue ou qu'on fait tourner la balle, retombe en ~0,6 s
  float tgt = dev * 0.8f + dbgW / 700.0f;
  if (tgt > 1.0f) tgt = 1.0f;
  if (tgt > flameAgit) flameAgit = tgt;
  else { flameAgit -= dt / 0.6f; if (flameAgit < 0) flameAgit = 0; }

  // lancer : chute libre franche pendant FF_MIN_S -> la balle est "en l'air" (pas de flash : il est réservé à la réception)
  if (flameLaunchCool > 0) flameLaunchCool -= dt;
  if (!flameAirborne) {
    flameFF = (am < FREEFALL_G) ? flameFF + dt : 0;
    if (flameFF >= FF_MIN_S && flameLaunchCool <= 0) {
      flameAirborne = true;                            // V37 : le lancer ne déclenche plus de flash (seule la réception en fait un)
      flameLaunchCool = 0.40f;
    }
  } else if (am > 0.8f) {                              // de nouveau portée : plus en l'air
    flameFF += dt;
    if (flameFF > 0.12f) { flameAirborne = false; flameFF = 0; }
  } else flameFF = 0;

  // choc (lancer, réception, coup) : la flamme jaillit
  if (flameB < 0.30f) flameAirT += dt;                 // en chute libre (la balle est en l'air)
  else flameAirT = 0;
  float amc = dbgAm - fminf(1.5f, spin);               // choc, sans la force centrifuge d'une balle qui tourne vite
  if (flameImpactCool > 0) flameImpactCool -= dt;
  else if (amc > FLAME_IMPACT_G) {
    flameImpactCool = 0.25f;
    flameBoost = 1.0f;
#if FLAME_FLASH_MS > 0
    if (flameAirT >= FLAME_FLASH_MIN_AIR_S) flameFlash = FLAME_FLASH_MS * 0.001f;   // retombée dans la main : flash
#endif
    flameAirT = 0;
    flameAirborne = false; flameFF = 0;
  }
}

// Une image de flamme (~60 par seconde).
void flameFrame(float dt) {
  const float TWO_PI_F = 6.2831853f;
  flameT += dt; if (flameT > 3000.0f) flameT -= 3000.0f;
  flameAng += FLAME_SWIRL * (1.0f + 2.0f * flameAgit) * dt;      // plus agitée : tourbillonne plus vite
  while (flameAng > TWO_PI_F) flameAng -= TWO_PI_F;
  flameRise += FLAME_RISE * (1.0f + flameAgit) * dt;
  if (flameRise > 4000.0f) flameRise -= 4000.0f;
  flameBoost -= dt / FLAME_BOOST_S;
  if (flameBoost < 0) flameBoost = 0;
  flameFwdFix();

  // direction de la flamme : le "haut" physique, penché à l'opposé de la vitesse (le vent relatif la rabat)
  float B = (flameB - 0.2f) / 0.6f;                    // 1 = flamme normale, 0 = boule de feu (chute libre)
  if (B < 0) B = 0;
  if (B > 1) B = 1;
  float vu = dot3(windV, up);
  float lat[3] = {windV[0] - up[0] * vu, windV[1] - up[1] * vu, windV[2] - up[2] * vu};
  float lm = norm3(lat);
  float d[3] = {up[0], up[1], up[2]};
  if (lm > 0.05f) {
    float lean = lm / FLAME_WIND_REF_MS;
    if (lean > 1.4f) lean = 1.4f;
    float kk = -lean / lm * B;
    for (int j = 0; j < 3; j++) d[j] += lat[j] * kk;
    normalize3(d);
  }
  // repère de la flamme : d = vertical, fw = devant (fixe dans le monde), rt = droite
  float fd = dot3(flameFwd, d);
  float fw[3] = {flameFwd[0] - d[0] * fd, flameFwd[1] - d[1] * fd, flameFwd[2] - d[2] * fd};
  if (norm3(fw) < 0.2f) { fw[0] = flameFwd[0]; fw[1] = flameFwd[1]; fw[2] = flameFwd[2]; }
  normalize3(fw);
  float rt[3];
  cross3(d, fw, rt);

  float Hf = 1.0f + 0.45f * flameAgit + 0.60f * flameBoost;   // hauteur de la flamme
  float vk = vu / 3.0f;                                // monte vite : flamme rabattue ; descend : étirée
  if (vk > 1) vk = 1;
  if (vk < -1) vk = -1;
  Hf *= 1.0f - 0.40f * vk;
  float amp = FLAME_AMP * (1.0f + 1.0f * flameAgit);   // plus d'écart entre les faces quand la balle est agitée
  float breath = 1.0f + FLAME_FLICKER * (vnoise(flameRise * 0.7f, 21) - 0.5f) * 2.0f;
  float pulse = (vnoise(flameRise * 1.1f, 9) - 0.5f) * 0.20f;                     // pulsation de la boule de feu
  float front = 1.5f * (1.0f - flameBoost);            // position de la vague de feu qui monte après un choc
  float up_k = 1.0f - expf(-dt / FLAME_TAU_UP_S);
  float dn_k = 1.0f - expf(-dt / FLAME_TAU_DOWN_S);
  for (int i = 0; i < NUM_LEDS; i++) {
    float X = dot3(ledDir[i], fw);                     // devant / derrière
    float Y = dot3(ledDir[i], d);                      // bas (-1) / haut (+1)
    float Z = dot3(ledDir[i], rt);                     // droite / gauche
    float y01 = 0.5f + 0.5f * Y;
    // les remous tournent autour de l'axe vertical (vrille selon la hauteur) et montent avec le temps
    float th = flameAng + FLAME_TWIST * Y;
    float c = cosf(th), s = sinf(th);
    float xr = X * c - Z * s, zr = X * s + Z * c;
    float n = fbm3(xr * FLAME_SCALE, Y * FLAME_SCALE - flameRise, zr * FLAME_SCALE, 3);
    float uu = y01 + (n - 0.5f) * amp * (0.35f + 0.65f * y01);        // le bas reste stable, le haut danse
    float P = smooth01(1.0f - uu / Hf);                // 1 en bas -> 0 en haut, dégradé doux
    float target = FLAME_TOP_HEAT + (1.0f - FLAME_TOP_HEAT) * P * breath;
    float dq = y01 - front;
    target += 0.50f * expf(-dq * dq * 16.0f) * (flameBoost > 0 ? 1.0f : 0.0f) + 0.25f * flameBoost;   // choc : vague de feu + flash
    // boule de feu (chute libre) : plus de haut ni de bas, des remous rapides qui tournent dans tous les sens
    float th2 = flameAng * 2.2f + 1.3f * Y;
    float c2 = cosf(th2), s2 = sinf(th2);
    float nb = fbm3((X * c2 - Z * s2) * 1.3f * FLAME_SCALE, (Y + 0.5f * flameRise) * 1.3f * FLAME_SCALE, (X * s2 + Z * c2) * 1.3f * FLAME_SCALE, 11);
    float hb = 0.70f + pulse + (nb - 0.5f) * 1.9f;
    target = hb * (1.0f - B) + target * B;
    target += flameSparkOf(i, y01);
    if (target > 1.0f) target = 1.0f;
    if (target < 0.0f) target = 0.0f;
    if (flameSnap) flameHeat[i] = target;
    else flameHeat[i] += (target - flameHeat[i]) * (target > flameHeat[i] ? up_k : dn_k);
  }
  flameSnap = false;

  // affichage : la luminosité est appliquée ici (bande à 255) pour que l'arrondi aléatoire lisse les faibles niveaux
  float lvl = BRIGHTNESS / 255.0f;
  if (flameFlash > 0) {                                // flash de réception : toutes les LED à fond, très court
    flameFlash -= dt;
    float r, g, b;
    flamePalette(1.0f, r, g, b);                       // couleur la plus chaude de la flamme, ramenée à 255
    float mx = fmaxf(r, fmaxf(g, b));
    if (mx < 1.0f) mx = 1.0f;
    r = 255.0f * r / mx; g = 255.0f * g / mx; b = 255.0f * b / mx;
    r += FLAME_FLASH_WHITE * (255.0f - r); g += FLAME_FLASH_WHITE * (255.0f - g); b += FLAME_FLASH_WHITE * (255.0f - b);
    for (int i = 0; i < NUM_LEDS; i++) strip.setPixelColor(i, (uint8_t)(r + 0.5f), (uint8_t)(g + 0.5f), (uint8_t)(b + 0.5f));
    stripShow();
    return;
  }
  for (int i = 0; i < NUM_LEDS; i++) {
    float r, g, b;
    float hh = flameHeat[i];
    hh += FLAME_CONTRAST * (smooth01(hh) - hh);        // courbe en S : plus de contraste
    flamePalette(hh, r, g, b);
    float k = ledGain[i] * lvl;
    strip.setPixelColor(i, dith(r * k), dith(g * k), dith(b * k));
  }
  stripShow();
}

void sloshReset();
void apexReset() {
  fstate = FS_HOLD; vz = 0;
  ffTime = endTime = stillTime = tFlight = 0;
  apexPending = false;
  hueFrom = hueTarget = hueShown = 0;
  fading = false; needShow = true;
  solidFading = false; solidInit = false;
  catchEvent = false; altIdx = 0;
  strobeApexDone = false; strobeApexLeft = 0;
  gravInv = false; gravApexDone = false;
  strobeHue = 0; strobeTick = (uint8_t)(STROBE_EVERY - 1); strobeWasFlight = false; throwSpeed = 0; zeroAfter = 0; flightApexT = 0;
  flameReset();
  sloshReset();
}

void hsvToRgb(float h, float &r, float &g, float &b) {   // saturation et valeur à fond
  h = fmodf(h, 360.0f);
  if (h < 0) h += 360.0f;
  float hp = h / 60.0f;
  int i = (int)hp;
  float f = hp - i;
  switch (i) {
    case 0:  r = 1;     g = f;     b = 0;     break;
    case 1:  r = 1 - f; g = 1;     b = 0;     break;
    case 2:  r = 0;     g = 1;     b = f;     break;
    case 3:  r = 0;     g = 1 - f; b = 1;     break;
    case 4:  r = f;     g = 0;     b = 1;     break;
    default: r = 1;     g = 0;     b = 1 - f; break;
  }
}

void triggerApex(uint32_t now) {
  float base = fading ? hueTarget : hueShown;
  hueFrom = hueShown;
  hueTarget = base + HUE_STEP_DEG;
  fadeT0 = now;
  fading = true;
#if DEBUG_SERIAL
  if (Serial) Serial.println("  >>> SOMMET : changement de couleur");
#endif
}

void startFlight(uint32_t now) {
  fstate = FS_FLIGHT;
  strobeApexDone = false; strobeApexLeft = 0;
  gravApexDone = false;
  flightVz0 = vz;
  tFlight = 0; endTime = 0;
  apexPending = false;
  float rem = -1;
  heightM = 0; heightCls = 0;
  if (vz > MIN_THROW_VZ) {
    rem = vz / G_MS2;                                  // temps restant jusqu'au sommet (physique)
    float remH = rem;                                  // V43 : même estimation pour la HAUTEUR, avec moins d'influence du vol précédent
    if (haveHist && HISTORY_WEIGHT > 0) {
      float b = 0.5f * flightHist - FF_MIN_S;          // estimation d'après le vol précédent
      if (b > 0.03f) {
        float ratio = rem / b;
        if (ratio > 0.5f && ratio < 2.6f) {
          rem = (1.0f - HISTORY_WEIGHT) * rem + HISTORY_WEIGHT * b;
          remH = (1.0f - HEIGHT_HISTORY_WEIGHT) * remH + HEIGHT_HISTORY_WEIGHT * b;
        }
      }
    }
    if (rem < 0.03f) rem = 0.03f;
    if (rem > 1.5f) rem = 1.5f;
    if (remH < 0.03f) remH = 0.03f;
    if (remH > 1.5f) remH = 1.5f;
    {                                                  // V43 : hauteur du lancer = g.t²/2, t = temps du lâcher au sommet
      float tUp = remH + FF_MIN_S;
      heightM = 0.5f * G_MS2 * tUp * tUp * HEIGHT_CAL;
      heightCls = (heightM >= HEIGHT_T2_M) ? 2 : (heightM >= HEIGHT_T1_M) ? 1 : 0;
    }
    apexAtMs = now + (uint32_t)(rem * APEX_TIME_SCALE * 1000.0f);
    apexPending = true;
    throwSpeed = G_MS2 * (rem + FF_MIN_S);             // vitesse au lâcher déduite du temps restant jusqu'au sommet
    flightApexT = rem * APEX_TIME_SCALE;
  } else { throwSpeed = 0; flightApexT = 0; }          // lâcher sans montée : pas de sommet prévu
#if DEBUG_SERIAL
  if (Serial) {
    Serial.print("LANCER : vitesse verticale = "); Serial.print(vz, 2); Serial.print(" m/s");
    if (apexPending) {
      Serial.print("  -> sommet dans "); Serial.print((int)(rem * 1000)); Serial.print(" ms, hauteur ~ ");
      Serial.print(vz * vz / (2 * G_MS2) * 100.0f, 0); Serial.print(" cm ; HAUTEUR estimee ");
      Serial.print(heightM * 100.0f, 0); Serial.print(" cm -> classe "); Serial.println((int)heightCls + 1);
    } else Serial.println("  (pas de sommet : chute ou lancer trop faible)");
  }
#endif
}

void endFlight() {
  float T = tFlight + FF_MIN_S;                        // durée réelle du vol
  bool valid = (flightVz0 > MIN_THROW_VZ && T > 0.15f && T < 2.5f);
#if DEBUG_SERIAL
  if (Serial) {
    Serial.print("RATTRAPAGE : vol de "); Serial.print((int)(T * 1000)); Serial.print(" ms");
    if (valid) {
      Serial.print("  (hauteur d'apres la duree : "); Serial.print(G_MS2 * T * T / 8.0f * 100.0f, 0); Serial.print(" cm ; ");
      Serial.print("vitesse de lancer estimee "); Serial.print(flightVz0 + G_MS2 * FF_MIN_S, 2);
      Serial.print(" m/s ; d'apres la duree g*T/2 = "); Serial.print(G_MS2 * T / 2, 2); Serial.print(" m/s)");
    }
    Serial.println();
  }
#endif
  if (valid) {
    flightHist = haveHist ? 0.5f * (flightHist + T) : T;
    haveHist = true;
  }
  vz = 0;                                              // repart de zéro (l'impact sature l'accéléromètre : son intégrale est fausse)
  zeroAfter = CATCH_SETTLE_S;
  if (tFlight <= 3.0f && T >= CATCH_MIN_S) catchEvent = true;   // vraie réception
  apexPending = false;                                 // sommet non atteint si rattrapée trop tôt
  fstate = FS_HOLD;
  ffTime = 0; stillTime = 0;
}

void apexStep(float dt, uint32_t now) {
  float am = norm3(gAb);
  float az = (dot3(up, gAb) - 1.0f) * G_MS2;           // accélération verticale vraie (m/s2)
  float wr = dbgW * DEG2RAD;                           // vitesse de rotation (rad/s)
  float spin = wr * wr * IMU_RADIUS_M / G_MS2;         // force centrifuge approximative vue par l'IMU (g)
  if (fstate == FS_HOLD) {
    if (zeroAfter > 0) {                               // juste après une réception : on laisse l'impact se calmer
      zeroAfter -= dt;
      ffTime = 0; stillTime = 0;
      if (zeroAfter <= 0) vz = 0;
      return;
    }
    vz += az * dt;
    if (vz > MAX_VZ) vz = MAX_VZ;
    if (vz < -MAX_VZ) vz = -MAX_VZ;
    float dev = fabsf(am - 1.0f);
    if (dev < 0.12f) vz -= vz * dt / VZ_LEAK_S;        // |a| ~ 1 g : rien à intégrer, on oublie la dérive
    stillTime = (dev < 0.12f && dbgW < 60.0f) ? stillTime + dt : 0;
    if (stillTime > 0.15f) vz = 0;                     // balle quasi immobile : vitesse nulle
    float ffThr = FREEFALL_G + fminf(0.30f, spin);     // une balle qui tourne vite voit un peu de force centrifuge
    ffTime = (am < ffThr) ? ffTime + dt : 0;
    if (ffTime >= FF_MIN_S) startFlight(now);
  } else {
    tFlight += dt;
    vz = flightVz0 - G_MS2 * tFlight;                  // parabole : seule la gravité agit
    if (apexPending && (int32_t)(now - apexAtMs) >= 0) {
      apexPending = false;
      triggerApex(now);
    }
    float endThr = FLIGHT_END_G + fminf(0.40f, spin);
    endTime = (am > endThr) ? endTime + dt : 0;
    bool sc = (anim == ANIM_SYNCCOL || anim == ANIM_FLASHES);   // V44/V45 : dans les effets Synchro et Flashs, la réception est détectée plus vite
    bool hit = sc && am > SYNCCOL_FAST_G + fminf(0.40f, spin);
    if (endTime >= (sc ? SYNCCOL_END_S : FLIGHT_END_S) || hit || tFlight > 3.0f) endFlight();
  }
}

// ============================ GRAVITE : LIQUIDE DANS LA BALLE ============================
// La surface du liquide est un vecteur "normale" sn (repère de la balle) qui suit le vrai haut `up` à travers
// un ressort amorti : une secousse ou un choc la fait osciller, puis elle se remet à plat. Des vaguelettes
// (proportionnelles à l'agitation) déplacent localement la limite entre les deux couleurs pour les mélanger.
// En l'air : pas de liquide (haut/bas simple) ; les couleurs s'inversent au sommet de la parabole.
#define SLOSH_FREQ_HZ      2.2f      // fréquence de balancement de la surface (Hz)
#define SLOSH_DAMPING      0.25f     // amortissement : 0,25 -> remis à plat à ~3 % en 1 s ; plus grand = s'arrête plus vite
#define SLOSH_ACC_GAIN     0.5f      // sensibilité aux secousses (0 = le liquide ne bouge pas)
#define SLOSH_RIPPLE       0.30f     // amplitude max des vaguelettes (0 = surface sans vaguelettes)
#define SLOSH_ENERGY_TAU_S 0.30f     // les vaguelettes disparaissent en ~1 s
float sn[3] = {0, 1, 0}, sv[3] = {0, 0, 0};   // normale de la surface et sa vitesse
float slE = 0, slT = 0;                        // agitation (0..1) et temps pour les vaguelettes

void sloshReset() {
  for (int k = 0; k < 3; k++) { sn[k] = up[k]; sv[k] = 0; }
  slE = 0; slT = 0;
}

void sloshStep(float dt) {
  if (fstate == FS_FLIGHT) {                           // en l'air : pas de vagues, haut/bas simple
    for (int k = 0; k < 3; k++) { sn[k] = up[k]; sv[k] = 0; }
    slE = 0;
    return;
  }
  slT += dt;
  float al[3];                                         // accélération linéaire (g) vue dans le repère de la balle
  for (int k = 0; k < 3; k++) al[k] = gAb[k] - up[k];
  float am = norm3(al);
  float eff = am - 0.12f;                              // zone morte : bruit et force centrifuge légère
  if (eff < 0) eff = 0;
  if (eff > 3.0f) eff = 3.0f;
  float tg[3] = {up[0], up[1], up[2]};
  if (am > 1e-3f && eff > 0) for (int k = 0; k < 3; k++) tg[k] += SLOSH_ACC_GAIN * al[k] / am * eff;
  normalize3(tg);
  const float w0 = 2.0f * 3.14159265f * SLOSH_FREQ_HZ;
  const float K = w0 * w0, C = 2.0f * SLOSH_DAMPING * w0;
  for (int k = 0; k < 3; k++) sv[k] += (K * (tg[k] - sn[k]) - C * sv[k]) * dt;
  for (int k = 0; k < 3; k++) sn[k] += sv[k] * dt;
  normalize3(sn);
  float d = dot3(sv, sn);                              // la vitesse reste tangente à la sphère
  for (int k = 0; k < 3; k++) sv[k] -= d * sn[k];
  float drive = 0.45f * eff + 0.05f * norm3(sv);       // agitation : secousse en cours + surface qui bouge
  if (drive > 1.0f) drive = 1.0f;
  slE *= expf(-dt / SLOSH_ENERGY_TAU_S);
  if (drive > slE) slE = drive;
}

void renderGravity() {
  if (fstate == FS_FLIGHT && !gravApexDone && flightApexT > 0 && tFlight >= flightApexT) {   // sommet : haut et bas s'inversent
    gravApexDone = true;
    gravInv = !gravInv;                                // et ça reste ainsi (même dans la main) jusqu'au sommet suivant
  }
  bool inv = gravInv;
  float ph1 = 2.0f * 3.14159265f * 2.3f * slT, ph2 = -2.0f * 3.14159265f * 3.4f * slT;
  float amp = SLOSH_RIPPLE * slE;
  for (int i = 0; i < NUM_LEDS; i++) {
    float s = dot3(ledDir[i], sn);                     // -1 (bas) .. +1 (haut)
    if (amp > 0.002f)
      s += amp * (0.6f * sinf(ph1 + 5.0f * ledDir[i][0] + 3.0f * ledDir[i][1]) + 0.4f * sinf(ph2 + 4.0f * ledDir[i][2] - 5.0f * ledDir[i][1]));
    float m;
    if (BLEND_WIDTH < 0.001f) m = (s > 0) ? 1.0f : 0.0f;
    else {
      float x = s / BLEND_WIDTH * 0.5f + 0.5f;
      if (x < 0) x = 0;
      if (x > 1) x = 1;
      m = x * x * (3.0f - 2.0f * x);                   // dégradé doux
    }
    if (inv) m = 1.0f - m;
    float r, gr, b;
    hsvToRgb(PAL[palIdx].gradBottom + (PAL[palIdx].gradTop - PAL[palIdx].gradBottom) * m, r, gr, b);
    float k = ledGain[i] * 255.0f;
    strip.setPixelColor(i, (uint8_t)(r * k + 0.5f), (uint8_t)(gr * k + 0.5f), (uint8_t)(b * k + 0.5f));
  }
  stripShow();
}

void renderApex(uint32_t now) {
  if (fading) {
    float x = (FADE_MS > 0) ? (float)(now - fadeT0) / (float)FADE_MS : 1.0f;
    if (x >= 1.0f) {
      fading = false;
      hueShown = fmodf(hueTarget, 360.0f);
      hueFrom = hueTarget = hueShown;
    } else hueShown = hueFrom + (hueTarget - hueFrom) * x;
    needShow = true;
  }
  if (!needShow) return;                               // rien n'a changé : on n'envoie rien
  needShow = false;
  float r, g, b;
  hsvToRgb(hueShown, r, g, b);
  for (int i = 0; i < NUM_LEDS; i++) {
    float k = ledGain[i] * 255.0f;
    strip.setPixelColor(i, (uint8_t)(r * k + 0.5f), (uint8_t)(g * k + 0.5f), (uint8_t)(b * k + 0.5f));
  }
  stripShow();
}

void setSolidTarget(const uint8_t c[3], uint32_t now) {
  float t[3] = {c[0] / 255.0f, c[1] / 255.0f, c[2] / 255.0f};
  if (!solidInit) {                                    // premier affichage : pas de fondu
    for (int k = 0; k < 3; k++) solidFrom[k] = solidShown[k] = solidTarget[k] = t[k];
    solidInit = true; solidFading = false; needShow = true;
    return;
  }
  if (t[0] == solidTarget[0] && t[1] == solidTarget[1] && t[2] == solidTarget[2]) return;
  for (int k = 0; k < 3; k++) { solidFrom[k] = solidShown[k]; solidTarget[k] = t[k]; }
  solidT0 = now;
  solidFading = true;
}

// V44 : les 5 couleurs de l'effet Synchro, par gamme (bien différentes entre elles ET d'une couleur à la suivante)
const uint8_t SYNCCOL[PAL_COUNT][5][3] = {
  {{255, 0, 0},   {0, 255, 40},   {0, 60, 255},   {255, 200, 0},  {200, 0, 255}},   // arc-en-ciel : rouge, vert, bleu, jaune, violet-magenta
  {{255, 10, 0},  {255, 240, 0},  {255, 0, 170},  {255, 240, 210}, {160, 0, 255}},   // chaude : rouge, jaune, rose vif, blanc chaud, violet
  {{0, 255, 40},  {0, 90, 255},   {255, 230, 0},  {0, 230, 200},  {235, 255, 235}},  // verte : vert, bleu, jaune, turquoise, blanc
  {{60, 255, 100}, {150, 60, 255}, {0, 220, 255}, {235, 250, 255}, {10, 40, 255}},   // froide : vert d'eau, violet, cyan, blanc glacé, bleu
  {{140, 0, 255}, {255, 100, 0},  {0, 80, 255},   {255, 200, 255}, {255, 0, 150}}    // violette : violet, orange, bleu, rose pâle, rose vif
};

void renderSolid(uint32_t now) {
  if (solidFading) {
    float x = (SOLID_FADE_MS > 0) ? (float)(now - solidT0) / (float)SOLID_FADE_MS : 1.0f;
    if (x >= 1.0f) { x = 1.0f; solidFading = false; }
    for (int k = 0; k < 3; k++) solidShown[k] = solidFrom[k] + (solidTarget[k] - solidFrom[k]) * x;
    needShow = true;
  }
  if (!needShow) return;
  needShow = false;
  for (int i = 0; i < NUM_LEDS; i++) {
    float k = ledGain[i] * 255.0f;
    strip.setPixelColor(i, (uint8_t)(solidShown[0] * k + 0.5f), (uint8_t)(solidShown[1] * k + 0.5f),
                        (uint8_t)(solidShown[2] * k + 0.5f));
  }
  stripShow();
}

// V46 : effet « Flashs » : 5 couleurs qui tournent. Chaque événement (lancer, sommet, réception) = flash plein feu de la couleur SUIVANTE du cycle,
// puis la balle reste de la teinte pastel de ce flash jusqu'au prochain événement.
const uint8_t FLASHCOL[PAL_COUNT][5][3] = {          // [gamme][couleur du cycle][RVB] : voisines bien différentes (le cycle boucle)
  {{0, 255, 40},   {255, 0, 0},    {190, 0, 255},  {255, 200, 0},  {0, 170, 255}},    // arc-en-ciel : vert, rouge, violet, jaune, bleu clair
  {{255, 230, 0},  {255, 0, 170},  {120, 255, 0},  {255, 90, 0},   {160, 0, 255}},    // chaude : jaune, rose, vert anis, orange, violet
  {{0, 255, 40},   {0, 90, 255},   {255, 230, 0},  {0, 230, 200},  {255, 60, 0}},     // verte : vert, bleu, jaune, turquoise, orange vif
  {{60, 255, 100}, {10, 40, 255},  {200, 0, 255},  {0, 220, 255},  {130, 100, 255}},  // froide : vert d'eau, bleu, violet, cyan, bleu-violet clair
  {{140, 0, 255},  {255, 100, 0},  {0, 80, 255},   {255, 0, 150},  {0, 230, 200}}     // violette : violet, orange, bleu, rose, turquoise
};
float flashLeft = 0;                                  // durée restante du flash en cours (s)
bool flWas = false, flApexDone = false, flSeeded = false;
uint8_t flIdx = 0;                                    // couleur courante du cycle (0..4)
void flashesFire() {
  flIdx = (uint8_t)((flIdx + 1) % 5);                 // chaque événement passe à la couleur suivante
  const uint8_t *c = FLASHCOL[palIdx][flIdx];
  flashLeft = FLASH_MS * 0.001f;
  setStripLevel(255);
  for (int i = 0; i < NUM_LEDS; i++) strip.setPixelColor(i, c[0], c[1], c[2]);
  stripShow();
}
void flashesShow(float dt, uint32_t now) {
  if (!flSeeded) { flSeeded = true; flIdx = (uint8_t)((NRF_FICR->DEVICEID[0] >> 3) % 5); }   // chaque balle démarre à un endroit différent du cycle
  if (flashLeft > 0) {
    flashLeft -= dt;
    if (flashLeft <= 0) { flashLeft = 0; setStripLevel(BRIGHTNESS); needShow = true; }   // fin du flash : retour à la teinte pastel
  }
  if (fstate == FS_FLIGHT) {
    if (!flWas) { flWas = true; flApexDone = false; flashesFire(); }                     // lancer
    else if (!flApexDone && flightApexT > 0 && tFlight >= flightApexT) { flApexDone = true; flashesFire(); }   // sommet
  } else flWas = false;
  if (catchEvent) { catchEvent = false; flashesFire(); }                                  // réception
  if (flashLeft > 0) return;
  const uint8_t *c = FLASHCOL[palIdx][flIdx];                                             // pastel = flash + FLASH_PASTEL de blanc
  uint8_t p[3];
  for (int k = 0; k < 3; k++) p[k] = (uint8_t)(c[k] + (255 - c[k]) * FLASH_PASTEL + 0.5f);
  setSolidTarget(p, now);
  renderSolid(now);
}

void synccolShow(uint32_t now) {                       // V44 : affiche tout de suite la couleur Synchro courante
  setSolidTarget(SYNCCOL[palIdx][kIdx], now);
  renderSolid(now);
}

// Teinte d'un flash : phase (0..360) + écart selon la hauteur s de la LED (-1..+1), dans la plage de la gamme
float strobeHueFor(float phase, float s) {
  const Palette &P = PAL[palIdx];
  float p = phase / 360.0f + s * (STROBE_SPATIAL_DEG / 720.0f);
  p -= floorf(p);
  if (P.strobeSpan >= 359.0f) return P.strobeLo + 360.0f * p;
  float t = (p < 0.5f) ? 2.0f * p : 2.0f - 2.0f * p;            // aller-retour entre les deux extrémités de la gamme
  return P.strobeLo + P.strobeSpan * t;
}

// V46 : effet « Arc-en-ciel » : éteinte dans la main ; en l'air, la teinte parcourt la gamme du lancer (x = 0) à la réception (x = 1)
float rbHue0 = 0;                                      // teinte de départ du vol courant
bool rbWas = false, rbSeeded = false;
void rainbowShow(uint32_t now) {
  if (!rbSeeded) { rbSeeded = true; rbHue0 = (float)((NRF_FICR->DEVICEID[0] >> 5) % 5) * RAINBOW_STEP_DEG; }   // chaque balle a sa teinte de départ
  if (fstate == FS_FLIGHT) {
    if (!rbWas) { rbWas = true; rbHue0 += RAINBOW_STEP_DEG; if (rbHue0 >= 360.0f) rbHue0 -= 360.0f; }          // chaque lancer repart d'une autre teinte
    float x = (flightApexT > 0) ? tFlight / (2.0f * flightApexT) : tFlight / 0.6f;
    if (x < 0) x = 0;
    if (x > 1) x = 1;
    float r, g, b;
    hsvToRgb(strobeHueFor(rbHue0 + RAINBOW_SWEEP_DEG * x, 0.0f), r, g, b);
    uint8_t c[3] = {(uint8_t)(r * 255.0f + 0.5f), (uint8_t)(g * 255.0f + 0.5f), (uint8_t)(b * 255.0f + 0.5f)};
    setSolidTarget(c, now);
  } else {
    rbWas = false;                                     // dans la main : faiblement allumée, de la couleur par laquelle commencera le prochain vol
    float hn = rbHue0 + RAINBOW_STEP_DEG;
    float r, g, b;
    hsvToRgb(strobeHueFor(hn, 0.0f), r, g, b);
    uint8_t c[3] = {(uint8_t)(r * 255.0f * RAINBOW_HAND_K + 0.5f), (uint8_t)(g * 255.0f * RAINBOW_HAND_K + 0.5f), (uint8_t)(b * 255.0f * RAINBOW_HAND_K + 0.5f)};
    setSolidTarget(c, now);
  }
  renderSolid(now);
}

// Un flash : allumé STROBE_ON_US puis éteint ; appelé une fois par période.
// Chaque LED reçoit une teinte qui dépend de sa hauteur réelle (le haut est resté en haut malgré
// la rotation de la balle) et toutes les teintes tournent très vite avec le temps.
void strobeFlight() {
  setStripLevel(STROBE_LEVEL);
  strobeHue += 360.0f * STROBE_RAINBOW_HZ * (STROBE_PERIOD_US * 1e-6f);
  if (strobeHue >= 360.0f) strobeHue -= 360.0f;
  for (int i = 0; i < NUM_LEDS; i++) {
    float s = dot3(ledDir[i], up);                     // -1 (bas) .. +1 (haut)
    float r, g, b;
    hsvToRgb(strobeHueFor(strobeHue, s), r, g, b);
    r += STROBE_WHITE * (1.0f - r); g += STROBE_WHITE * (1.0f - g); b += STROBE_WHITE * (1.0f - b);   // flash plus éclatant
    float k = 255.0f * ledGain[i] / ledGainMax;        // le plus faible éclairage est compensé, le max reste à 100 %
    strip.setPixelColor(i, (uint8_t)(r * k + 0.5f), (uint8_t)(g * k + 0.5f), (uint8_t)(b * k + 0.5f));
  }
  uint32_t t0 = micros();
  stripShow();
  while ((uint32_t)(micros() - t0) < (uint32_t)STROBE_ON_US) { }
  strip.clear();
  stripShow();                                         // éteint jusqu'au prochain flash
}

#if SYNC_ACTIVE
void bolasSetAnim(uint8_t pos);                       // (section MODE BOLAS)
#else
static inline void bolasSetAnim(uint8_t) {}
#endif
// La flamme applique la luminosité elle-même (bande à 255), les autres animations utilisent le réglage de la bande
void applyLevel() { setStripLevel(bolasOn ? (animPos == BOLAS_ANIM_FIRE ? 255 : BRIGHTNESS) : (anim == ANIM_FLAME ? 255 : BRIGHTNESS)); }

void cycleBrightness() {
  brightIdx = (brightIdx + 1) % 3;                     // moyen -> fort -> faible -> moyen
  applyLevel();
  needShow = true;                                     // les animations se réaffichent avec le nouveau niveau
#if DEBUG_SERIAL
  if (Serial) { Serial.print("Luminosite : niveau "); Serial.print(brightIdx + 1); Serial.print("/3 ("); Serial.print(BRIGHTNESS); Serial.println(")"); }
#endif
}

void setAnimation(uint8_t pos) {                        // changement net : la nouvelle animation s'affiche tout de suite
  if (bolasOn) { bolasSetAnim(pos); return; }          // mode bolas : ses propres animations
  animPos = pos;
  anim = ANIM_ORDER[pos];
#if PAL_RESET_ON_MODE_CHANGE
  palIdx = 0;                                          // retour à la gamme de départ
#endif
  apexReset();
#if DEBUG_SERIAL
  if (Serial) { Serial.print("== Animation "); Serial.print(pos + 1); Serial.print(" : "); Serial.println(ANIM_NAME[anim]); }
#endif
  applyLevel();
  needShow = true;
}

void cyclePalette() {                                  // changement net de gamme, sans aperçu
  palIdx = (palIdx + 1) % PAL_COUNT;
  solidInit = false;                                   // les animations à couleur unie prennent la nouvelle couleur tout de suite
  needShow = true;
#if DEBUG_SERIAL
  if (Serial) { Serial.print("Gamme de couleurs : "); Serial.println(PAL_NAME[palIdx]); }
#endif
}

// ============================ SYNCHRO BLUETOOTH ============================
// Chaque balle annonce en permanence (annonce BLE non connectable, aucun appairage) son réglage :
// [0xFFFF][J][G][groupe][compteur 2 octets][émetteur 2 octets][animation][gamme][luminosité]
// et écoute celles des autres. Règle : le réglage au compteur le plus élevé gagne (à égalité, l'émetteur
// d'identifiant le plus grand). Un changement local = compteur + 1. Une balle qu'on allume part du
// compteur 0 : elle adopte donc dès qu'elle entend le groupe.
#if SYNC_ACTIVE
#define GAME_LEN 24      // annonce de jeu : [FFFF][J][M][groupe][id 2][partie][horloge 2][drapeaux][5 rôles x 2][compteur mouvements][mouvements validés][âge du dernier mouvement]
#define RX_MAX   25
#define SYNC_LEN 25      // [FFFF][J][G][groupe][compteur 2][auteur du réglage 2][anim][gamme][lum][ordre veille][id balle 2][drapeaux][ordre geste : compteur, cible 2, type][paramètres de l'ordre : anim|gamme<<4, luminosité][V44 : compteur d'événements Synchro][indice de couleur Synchro]
bool syncOn = false;
uint8_t syncGroup = SYNC_GROUP;                       // groupe radio en cours : SYNC_GROUP (jonglage) ou BOLAS_GROUP (mode bolas)
uint16_t syncSeq = 0, syncOwner = 0, syncMyId = 1;
extern bool btnInDownZone;
extern bool btnDown;                                  // (définis plus bas, section BOUTON)
extern uint32_t btnT;
void goToSleep();                                     // définie plus bas
bool gameOn = false;                                  // une partie est en cours (section JEUX)
uint8_t gameKind = 0;                                 // 0 = jeu 6-7, 1 = mode réflexe, 2 = Simon
uint32_t phJoinFailMs = 0;                            // V42 : dernier lancement de jeu annulé (faute de réponse des 4 autres balles) : drapeau 32 dans l'état du téléphone pendant 8 s
uint8_t phJoinFailN = 0;                              // ...et nombre de balles qui avaient répondu (0 à 3)
bool reflexFast = false;                              // true = la boucle tourne toutes les REFLEX_LOOP_US (attente du flash et flash)
uint8_t reflexFillPacket(uint8_t *d);                 // (section JEUX / MODE RÉFLEXE)
void reflexHandle(const struct RxPkt &pk);
void reflexStep(float dt, uint32_t now);
void reflexStartAsLeader(uint32_t now);
uint8_t simonFillPacket(uint8_t *d);                  // (section JEUX / SIMON)
void simonHandle(const struct RxPkt &pk);
void simonStep(float dt, uint32_t now);
void simonStartAsLeader(uint32_t now);
bool simonStartFromPhone(uint32_t now, int *nFound);
uint8_t gameFillPacket(uint8_t *d);                   // (section JEUX) annonce du jeu
void gameHandle(const struct RxPkt &pk);
void gameStartAsLeader(uint32_t now);
bool gameStartFromPhone(uint32_t now, int *nFound);   // (lancement depuis le téléphone : toutes les balles entendues, sans bouton)
bool reflexStartFromPhone(uint32_t now, int *nFound);
void phoneTick(uint32_t now);                         // (section PILOTAGE PAR TÉLÉPHONE)
void phoneChargeTick(uint32_t now);                   // V45 : idem pendant le mode charge (niveau de batterie seulement)
void gameStep(float dt, uint32_t now);
void bolasToggle();                                   // (section MODE BOLAS)
void bolasStep(float dt, uint32_t now);
bool syncSleepCmd = false;                            // true = on annonce l'ordre "tout le monde en veille"
uint32_t syncBootMs = 0;
bool syncSolo = false;                                // true = balle désynchronisée : réglage indépendant du groupe
bool gestConsumed = false;                            // l'appui en cours a déjà servi à un geste : il ne fait rien d'autre
uint8_t gCmdCtr = 0, gKind = 0;                       // dernier ordre de geste donné par CETTE balle (quand elle est l'arbitre)
uint8_t gArgA = 0, gArgB = 0;                         // paramètres de cet ordre (V39 : réglage individuel d'une balle)
uint32_t bolasAckUntil = 0;                           // jusqu'à cet instant l'annonce porte le drapeau 8 : "ordre bolas reçu, je change de groupe dans un instant"
bool gBsPend = false;                                 // cette balle a reçu un ordre bolas : elle change de groupe à gBsAt
uint8_t gBsKind = 0;
uint32_t gBsAt = 0;
uint16_t gTarget = 0;
bool gMatched = false;                                // geste reconnu : on attend (ou on a donné) l'ordre
uint16_t gPartner = 0;
uint32_t gMatchedAt = 0;
struct RxPkt { uint32_t ms; int8_t rssi; uint8_t len; uint8_t d[RX_MAX]; };   // annonce reçue, rangée par le Bluetooth, traitée par loop()
#define RX_RING 32
RxPkt rxRing[RX_RING];
volatile uint8_t rxHead = 0, rxTail = 0;              // file d'attente : le Bluetooth écrit, loop() lit
volatile uint32_t scanLastCb = 0;                     // dernière annonce reçue (chien de garde de l'écoute)
volatile bool scanResumeFail = false;                 // la reprise de l'écoute a échoué : à relancer
volatile bool scanHeard = false;                      // au moins une annonce reçue depuis la dernière relance (une pièce vide ne remplit pas le journal)
uint32_t grpRxMs = 0;                                 // dernière annonce reçue d'une balle de MON groupe (mode bolas : balle restée seule)
volatile uint32_t scanReports = 0, scanDup = 0, scanDrop = 0;
uint32_t scanRestarts = 0, advRestarts = 0, pollLast = 0, pollMaxGap = 0, wdCheckMs = 0;
struct Dup { bool used; uint8_t len; uint16_t id; uint32_t ms; uint8_t d[RX_MAX - 5]; };
Dup dups[6];                                          // dernière annonce rangée de chaque émetteur (pour filtrer les doublons)
struct CPeer { volatile uint16_t id; volatile uint32_t ms; volatile int8_t rssi; volatile uint8_t batt; };   // V45 : balles en charge entendues (annonce 'C')
CPeer cpeers[6];

// ----- journal des derniers événements (affiché sur demande par le port série) -----
enum { L_BOOT = 1, L_LOCAL, L_ADOPT, L_REPAIR, L_MATCH, L_SOLO, L_REJOIN, L_SCANRST, L_ADVRST, L_SLEEP, L_SLEEPOUT, L_GAME, L_GAMEEND, L_BOLAS, L_PHONE };
#if SYNC_LOG
struct LogEnt { uint32_t ms; uint8_t code; uint16_t a, b; };
LogEnt logBuf[32];
uint8_t logHead = 0, logCount = 0;
void syncLog(uint8_t code, uint16_t a = 0, uint16_t b = 0) {
  logBuf[logHead].ms = millis(); logBuf[logHead].code = code; logBuf[logHead].a = a; logBuf[logHead].b = b;
  logHead = (uint8_t)((logHead + 1) % 32);
  if (logCount < 32) logCount++;
}
#else
static inline void syncLog(uint8_t, uint16_t = 0, uint16_t = 0) {}
#endif
bool bleReady = false, bleScanning = false;           // Bluetooth démarré / écoute en cours
bool chargeSyncOn = false;                            // mode charge : on échange la phase de respiration
volatile uint32_t crxVer = 0, crxMs = 0;              // paquet "phase de charge" reçu (même verrou de séquence)
volatile bool crxNew = false;
volatile uint16_t crxId = 0, crxPhase = 0;
bool syncBurst = false;                               // annonces rapides en cours ?
uint32_t syncBurstEnd = 0;
uint16_t syncBurstIv = SYNC_BURST_ADV_MS;             // intervalle des annonces rapides en cours (20 ms, ou 30 ms pour un relais)

// ============================ PILOTAGE PAR TÉLÉPHONE (V38) ============================
// Chaque balle accepte UNE connexion Bluetooth (service UART Nordic, nom "Balle-XXXX") : la page web de commande
// (Chrome sur Android) se connecte à n'importe quelle balle, qui exécute les ordres et les relaie aux autres par la
// synchro habituelle (annonces). Tant qu'un téléphone est connecté, la balle continue d'annoncer (annonce non connectable).
// Commandes (texte, une par ligne, terminée par \n) :
//   A<n> animation   P<n> gamme   L<n> luminosité      (pour tout le groupe ; n = numéro à partir de 0)
//   G  lance le jeu 6-7 (cette balle = témoin, il faut 4 autres balles à portée)
//   R  lance le mode réflexe (5 balles ; le téléphone est déconnecté pendant la manche pour ne pas gêner la radio)
//   M  lance le Simon (5 balles ; cette balle = maître du jeu, le téléphone reste connecté)
//   B<id><id>  mode bolas pour les 2 balles désignées (identifiants à 4 chiffres hexa)     E  quitte le mode bolas
//   I<id>  la balle désignée clignote 3 fois en blanc (pour la repérer)     J  cette balle rejoint le groupe
//   Z  éteint toutes les balles     ?  état tout de suite
// Réponses : O (fait) ou !raison ; état toutes les secondes : S<id>,<anim>,<gamme>,<lum>,<drapeaux>,<nb anims>
//   (drapeaux : 1 = désynchronisée, 2 = bolas, 4 = jeu 6-7, 8 = réflexe, 16 = Simon, 32 = jeu annulé (balles qui ont répondu = bits 6 à 8)), puis P<id>,<solo>,<|rssi|> par balle entendue.
#if PHONE_ACTIVE
BLEUart bleuart;
volatile bool phoneConn = false, phoneEvt = false;    // changés par le Bluetooth (connexion / déconnexion), lus par loop()
volatile uint16_t phoneHdl = 0;
volatile uint8_t phRxHead = 0, phRxTail = 0;
uint8_t phRx[128];                                    // octets reçus du téléphone (le Bluetooth écrit, loop() lit)
char phCmd[24];
uint8_t phCmdLen = 0;
uint32_t phKickAt = 0;
uint8_t phLineIdx = 0;                                // ligne d'état envoyée à tour de rôle : 0 = cette balle, k = k-ième balle entendue
uint32_t phLineAt = 0;
#define PH_OUT 16
char phOut[PH_OUT][24];                               // lignes à envoyer au téléphone (au plus 2 notifications par 150 ms : la pile en garde 3 par intervalle de connexion (100 à 200 ms))
uint8_t phOutHead = 0, phOutTail = 0;
uint32_t phSentAt[2] = {0, 0};
bool phKick = false;                                  // déconnecter le téléphone dans un instant (manche de réflexe)
bool scanRspOn = false;                               // réponse d'annonce (nom + service) en place ?
struct PhOrd { uint16_t id; uint8_t kind, a, b; };    // ordre à envoyer à une autre balle
#define PH_Q 10
struct PhOrd phQ[PH_Q];                               // file d'ordres (envoyés un par un : un seul ordre à la fois dans l'annonce)
uint8_t phQHead = 0, phQTail = 0;
uint32_t phQAt = 0;
bool phWait = false;                                  // un ordre bolas est parti : on attend l'accusé de réception
struct PhOrd phCur;
uint32_t phWaitSince = 0, phWaitRetry = 0;
uint8_t phWaitTries = 0;
bool phSelfBolas = false;                             // puis cette balle change de groupe, en dernier

void phoneConnCb(uint16_t h) { phoneHdl = h; phoneConn = true; phoneEvt = true; }
void phoneDiscCb(uint16_t h, uint8_t reason) { (void)h; (void)reason; phoneConn = false; phoneEvt = true; }
void phoneRxCb(uint16_t h) {
  (void)h;
  while (bleuart.available()) {
    int c = bleuart.read();
    uint8_t nx = (uint8_t)((phRxHead + 1) & 127);
    if (nx != phRxTail) { phRx[phRxHead] = (uint8_t)c; phRxHead = nx; }
  }
}
// Type d'annonce : connectable (avec nom + service UART dans la réponse) tant qu'aucun téléphone n'est connecté ;
// non connectable pendant la connexion, en mode charge et pendant une manche de réflexe (la radio y est précieuse).
void bleAdvSetup(bool phoneOk) {
  if (phoneOk) {
    if (!scanRspOn) {
      Bluefruit.ScanResponse.clearData();
      Bluefruit.ScanResponse.addName();
      Bluefruit.ScanResponse.addService(bleuart);
      scanRspOn = true;
    }
    Bluefruit.Advertising.setType(phoneConn ? BLE_GAP_ADV_TYPE_NONCONNECTABLE_SCANNABLE_UNDIRECTED : BLE_GAP_ADV_TYPE_CONNECTABLE_SCANNABLE_UNDIRECTED);
  } else {
    if (scanRspOn) { Bluefruit.ScanResponse.clearData(); scanRspOn = false; }
    Bluefruit.Advertising.setType(BLE_GAP_ADV_TYPE_NONCONNECTABLE_NONSCANNABLE_UNDIRECTED);
  }
}
// V47 : pendant un jeu : annonce NON connectable mais SCANNABLE, réponse d'annonce (nom + service) conservée : on ne touche plus à la réponse d'annonce ni au type « non scannable »
void bleAdvSetupGame() {
  if (!scanRspOn) {
    Bluefruit.ScanResponse.clearData();
    Bluefruit.ScanResponse.addName();
    Bluefruit.ScanResponse.addService(bleuart);
    scanRspOn = true;
  }
  Bluefruit.Advertising.setType(BLE_GAP_ADV_TYPE_NONCONNECTABLE_SCANNABLE_UNDIRECTED);
}
#else
static inline void bleAdvSetup(bool) {}
static inline void bleAdvSetupGame() {}
#endif

void syncAdvertise() {
  if (!syncOn) return;
  Bluefruit.Advertising.setIntervalMS(syncBurst ? syncBurstIv : SYNC_ADV_MS, syncBurst ? syncBurstIv : SYNC_ADV_MS);
  if (gameOn) {                                       // pendant une partie : annonce du jeu à la place du réglage de jonglage
    uint8_t g[GAME_LEN];
    if (gameKind == 1) reflexFillPacket(g); else if (gameKind == 2) simonFillPacket(g); else gameFillPacket(g);
    Bluefruit.Advertising.stop();
    bleAdvSetupGame();                                // V47 : pendant un jeu : annonce non connectable mais scannable (comme la V44 qui marchait)
    Bluefruit.Advertising.clearData();
    Bluefruit.Advertising.addManufacturerData(g, GAME_LEN);
    Bluefruit.Advertising.start(0);
    return;
  }
  uint8_t d[SYNC_LEN] = {0xFF, 0xFF, 'J', 'G', syncGroup,
                         (uint8_t)(syncSeq & 0xFF), (uint8_t)(syncSeq >> 8),
                         (uint8_t)(syncOwner & 0xFF), (uint8_t)(syncOwner >> 8),
                         animPos, palIdx, brightIdx, (uint8_t)(syncSleepCmd ? 1 : 0),
                         (uint8_t)(syncMyId & 0xFF), (uint8_t)(syncMyId >> 8),
                         (uint8_t)((syncSolo ? 1 : 0) | ((GESTURE_ACTIVE && btnDown) ? 2 : 0) | ((GESTURE_ACTIVE && btnDown && btnInDownZone) ? 4 : 0) | (((int32_t)(bolasAckUntil - millis()) > 0) ? 8 : 0)),
                         gCmdCtr, (uint8_t)(gTarget & 0xFF), (uint8_t)(gTarget >> 8), gKind, gArgA, gArgB,
                         kCtr, kIdx, battByte()};
  advBatt = d[SYNC_LEN - 1];                          // V45 : niveau de batterie contenu dans cette annonce (syncPoll la relance s'il change)
  Bluefruit.Advertising.stop();                       // les données ne sont changées qu'à l'arrêt
  bleAdvSetup(true);                                  // connectable tant qu'aucun téléphone n'est connecté
  Bluefruit.Advertising.clearData();
  Bluefruit.Advertising.addManufacturerData(d, SYNC_LEN);
  Bluefruit.Advertising.start(0);
}

// Appelée par le Bluetooth (pas dans loop) à chaque annonce reçue : on range le paquet, loop() le traite
void syncScanCb(ble_gap_evt_adv_report_t *rep) {
  uint8_t b[RX_MAX + 4];
  uint32_t now = millis();
  scanLastCb = now; scanHeard = true;
  uint8_t n = Bluefruit.Scanner.parseReportByType(rep, BLE_GAP_AD_TYPE_MANUFACTURER_SPECIFIC_DATA, b, sizeof(b));
  bool head = n >= 9 && b[0] == 0xFF && b[1] == 0xFF && b[2] == 'J' && b[4] == syncGroup;
  if (head && b[3] == 'C') {
    crxVer = crxVer + 1;                              // paquet "phase de charge" : [FFFF][J][C][groupe][id 2 octets][phase 2 octets]
    crxId = (uint16_t)(b[5] | (b[6] << 8));
    crxPhase = (uint16_t)(b[7] | (b[8] << 8));
    crxMs = now;
    crxVer = crxVer + 1;
    crxNew = true;
    {                                                 // V45 : on retient aussi cette balle (identifiant, signal, batterie) pour la liste du téléphone
      uint16_t cid = (uint16_t)(b[5] | (b[6] << 8));
      CPeer *cp = &cpeers[0];
      for (int i = 0; i < 6; i++) {
        if (cpeers[i].id == cid && cpeers[i].ms) { cp = &cpeers[i]; break; }
        if (!cpeers[i].ms || (uint32_t)(now - cpeers[i].ms) > (uint32_t)(now - cp->ms)) cp = &cpeers[i];
      }
      cp->id = cid; cp->rssi = rep->rssi; cp->batt = (n >= 10) ? b[9] : (uint8_t)127; cp->ms = now | 1u;
    }
  } else if (head && ((b[3] == 'G' && n >= SYNC_LEN) || ((b[3] == 'M' || b[3] == 'R' || b[3] == 'S') && n >= GAME_LEN))) {
    bool isM = (b[3] != 'G');
    uint8_t len = isM ? GAME_LEN : SYNC_LEN;
    scanReports = scanReports + 1;
    uint16_t sid = isM ? (uint16_t)(b[5] | (b[6] << 8)) : (uint16_t)(b[13] | (b[14] << 8));
    Dup *dp = nullptr, *oldest = &dups[0];
    for (int i = 0; i < 6; i++) {
      if (dups[i].used && dups[i].id == sid) { dp = &dups[i]; break; }
      if (!dups[i].used || (uint32_t)(now - dups[i].ms) > (uint32_t)(now - oldest->ms)) oldest = &dups[i];
    }
    bool dup = dp && dp->len == len && (uint32_t)(now - dp->ms) < (uint32_t)SYNC_DUP_MS && memcmp(dp->d, b + 5, len - 5) == 0;
    if (dup) {
      scanDup = scanDup + 1;                          // même annonce que la précédente : inutile de déranger loop()
    } else {
      if (!dp) dp = oldest;
      dp->used = true; dp->id = sid; dp->ms = now; dp->len = len;
      memcpy(dp->d, b + 5, len - 5);
      uint8_t nx = (uint8_t)((rxHead + 1) % RX_RING);
      if (nx != rxTail) {                             // file pleine : on perd ce paquet (il sera répété dans 20 à 100 ms)
        rxRing[rxHead].ms = now;
        rxRing[rxHead].rssi = rep->rssi;
        rxRing[rxHead].len = len;
        for (uint8_t i = 0; i < len; i++) rxRing[rxHead].d[i] = b[i];
        __sync_synchronize();
        rxHead = nx;
      } else {
        scanDrop = scanDrop + 1;
      }
    }
  }
  if (!Bluefruit.Scanner.resume()) scanResumeFail = true;   // obligatoire pour continuer d'écouter ; si ça échoue, loop() relance l'écoute
}

// Démarre le Bluetooth (une seule fois par allumage, même si on passe du mode charge aux animations)
bool bleInit() {
  if (bleReady) return true;
  uint32_t id = NRF_FICR->DEVICEID[0] ^ (NRF_FICR->DEVICEID[1] * 2654435761u);
  syncMyId = (uint16_t)(id ^ (id >> 16));
  if (syncMyId == 0) syncMyId = 1;
  Bluefruit.autoConnLed(false);                       // pas de clignotement de la LED bleue de la carte
  if (!Bluefruit.begin(1, 1)) {
    if (Serial) Serial.println("SYNC : Bluetooth non demarre");
    return false;
  }
  Bluefruit.setTxPower(SYNC_TX_DBM);
  Bluefruit.Advertising.setType(BLE_GAP_ADV_TYPE_NONCONNECTABLE_NONSCANNABLE_UNDIRECTED);
#if PHONE_ACTIVE
  {
    char nm[16];
    snprintf(nm, sizeof(nm), "Balle-%04X", (unsigned)syncMyId);
    Bluefruit.setName(nm);                            // nom vu par le téléphone (dans la réponse d'annonce)
    Bluefruit.Periph.setConnectCallback(phoneConnCb);
    Bluefruit.Periph.setDisconnectCallback(phoneDiscCb);
    Bluefruit.Periph.setConnInterval(PHONE_CONN_MIN, PHONE_CONN_MAX);
    Bluefruit.Advertising.restartOnDisconnect(false); // c'est syncAdvertise() qui relance (selon l'état de la connexion)
    bleuart.begin();
    bleuart.setRxCallback(phoneRxCb);
  }
#endif
  Bluefruit.Scanner.setRxCallback(syncScanCb);
  Bluefruit.Scanner.filterMSD(0xFFFF);                // ignore tout ce qui n'est pas du fabricant 0xFFFF
  Bluefruit.Scanner.useActiveScan(false);
  bleReady = true;
  return true;
}

void syncBegin() {                                    // mode animations
  if (!bleInit()) return;
  if (bleScanning) { Bluefruit.Scanner.stop(); bleScanning = false; }
  Bluefruit.Advertising.stop();
  Bluefruit.Advertising.setIntervalMS(SYNC_ADV_MS, SYNC_ADV_MS);   // même intervalle en "rapide" et "lent"
  Bluefruit.Scanner.setIntervalMS(SYNC_SCAN_INTERVAL_MS, SYNC_SCAN_WINDOW_MS);
  chargeSyncOn = false;
  syncOn = true;
  syncBurst = false;
  syncBootMs = millis();
  scanLastCb = syncBootMs; scanResumeFail = false;
  syncLog(L_BOOT, syncMyId);
  syncAdvertise();
  Bluefruit.Scanner.start(0);
  bleScanning = true;
  if (Serial) { Serial.print("SYNC : Bluetooth actif, identifiant balle 0x"); Serial.println((unsigned long)syncMyId, HEX); }
}

#if CHARGE_SYNC_ACTIVE
void syncChargeBegin() {                              // mode charge : seule la phase de respiration est échangée
  if (!bleInit()) return;
  if (bleScanning) { Bluefruit.Scanner.stop(); bleScanning = false; }
  Bluefruit.Advertising.stop();
  Bluefruit.Advertising.setIntervalMS(CHARGE_SYNC_ADV_MS, CHARGE_SYNC_ADV_MS);
  Bluefruit.Scanner.setIntervalMS(CHARGE_SYNC_SCAN_INTERVAL_MS, CHARGE_SYNC_SCAN_WINDOW_MS);
  syncOn = false;
  chargeSyncOn = true;
  Bluefruit.Scanner.start(0);
  bleScanning = true;
}
void syncChargeAdvertise(uint16_t phase) {
  if (!chargeSyncOn) return;
  uint8_t d[10] = {0xFF, 0xFF, 'J', 'C', syncGroup,
                   (uint8_t)(syncMyId & 0xFF), (uint8_t)(syncMyId >> 8),
                   (uint8_t)(phase & 0xFF), (uint8_t)(phase >> 8), battByte()};   // V45 : + niveau de batterie
  Bluefruit.Advertising.stop();
  bleAdvSetup(true);                                  // V45 : mode charge : le téléphone peut se connecter (niveau de batterie de toutes les balles)
  Bluefruit.Advertising.clearData();
  Bluefruit.Advertising.addManufacturerData(d, 10);
  Bluefruit.Advertising.start(0);
}
bool syncChargePoll(uint16_t *who, uint16_t *phase, uint32_t *rxMs) {
  if (!crxNew) return false;
  uint32_t v = crxVer;
  if (v & 1) return false;
  uint16_t i = crxId, ph = crxPhase; uint32_t t = crxMs;
  if (v != crxVer) return false;
  crxNew = false;
  *who = i; *phase = ph; *rxMs = t;
  return true;
}
#endif

void syncStartBurst(bool relay = false) {             // annonces rapides : 20 ms pendant 1 s (changement local), 30 ms pendant 0,6 s (relais)
  uint32_t end = millis() + (uint32_t)(relay ? SYNC_RELAY_MS : SYNC_BURST_MS);
  uint16_t iv = relay ? SYNC_RELAY_ADV_MS : SYNC_BURST_ADV_MS;
  if (syncBurst) {                                    // une rafale est déjà en cours : on ne l'affaiblit jamais
    if ((int32_t)(end - syncBurstEnd) > 0) syncBurstEnd = end;
    if (iv < syncBurstIv) syncBurstIv = iv;
  } else {
    syncBurst = true; syncBurstEnd = end; syncBurstIv = iv;
  }
  syncAdvertise();
}

// À appeler après chaque changement fait sur CETTE balle (bouton)
void syncLocalChanged() {
  if (syncSolo) { syncLog(L_LOCAL, (uint16_t)((animPos << 8) | (palIdx << 4) | brightIdx), 0xFFFF); return; }   // désynchronisée (b=FFFF) : son réglage ne concerne qu'elle
  syncSeq = syncSeq + 1;
  syncOwner = syncMyId;
  syncLog(L_LOCAL, (uint16_t)((animPos << 8) | (palIdx << 4) | brightIdx), syncSeq);
  syncStartBurst();
}

// V44 : une réception vient d'avoir lieu sur CETTE balle (effet Synchro) : couleur suivante pour tout le groupe
void synccolFire() {
  kCtr = (uint8_t)(kCtr + 1);
  kIdx = (uint8_t)((kIdx + 1) % 5);
  if (syncOn && !syncSolo && !gameOn) { syncStartBurst(); kKickLeft = SYNCCOL_KICKS; kKickAt = millis() + (uint32_t)SYNCCOL_KICK_MS; }   // l'annonce part AVANT le calcul de l'affichage : c'est le trajet le plus long
}

// Prend le réglage (animation, gamme, luminosité) d'une autre balle
void applyState(uint8_t a, uint8_t p, uint8_t br) {
  if (a != animPos) setAnimation(a);                  // (remet la gamme à 0, d'où l'ordre ci-dessous)
  if (p != palIdx) { palIdx = p; solidInit = false; needShow = true; }
  if (br != brightIdx) { brightIdx = br; applyLevel(); needShow = true; }
}

// ---------- désynchronisation / resynchronisation (geste à 2 boutons) ----------
struct Peer {                                         // ce qu'on sait des autres balles entendues
  bool valid, solo, down, consumed, downZone, ack;
  uint16_t id, seq, owner;
  uint8_t anim, pal, bri, cmdCtr, batt;               // batt : octet batterie annoncé (voir battByte)
  uint32_t lastRx, downSince, cnt;
  int8_t rssi;
};
#define PEERS 6
Peer peers[PEERS];

struct Peer *peerGet(uint16_t id, uint32_t now, bool *isNew) {   // (« struct » : l'IDE Arduino met les prototypes avant les définitions de types)
  Peer *slot = nullptr;
  for (int i = 0; i < PEERS; i++) {
    if (peers[i].valid && peers[i].id == id) { *isNew = false; return &peers[i]; }
    if (!peers[i].valid && !slot) slot = &peers[i];
  }
  if (!slot) {                                        // table pleine : on remplace la plus ancienne
    slot = &peers[0];
    for (int i = 1; i < PEERS; i++) if ((uint32_t)(now - peers[i].lastRx) > (uint32_t)(now - slot->lastRx)) slot = &peers[i];
  }
  *slot = Peer();
  slot->valid = true; slot->id = id; slot->lastRx = now; slot->batt = 127;
  *isNew = true;
  return slot;
}

struct Peer *peerFind(uint16_t id) {                  // une balle déjà entendue (ou rien)
  for (int i = 0; i < PEERS; i++) if (peers[i].valid && peers[i].id == id) return &peers[i];
  return nullptr;
}

void gestureFlashRgb(uint8_t n, uint8_t r, uint8_t g, uint8_t b) {   // flashs de couleur (blanc : confirmations ; rouge : échec)
  setStripLevel(BRIGHTNESS);
  for (uint8_t k = 0; k < n; k++) {
    fillAll(r, g, b); stripShow(); delay(GESTURE_FLASH_MS);
    strip.clear(); stripShow(); delay(GESTURE_FLASH_MS);
  }
  applyLevel();
  solidInit = false;
  needShow = true;
}

void gestureFlash(uint8_t n) { gestureFlashRgb(n, 255, 255, 255); }   // 1 flash blanc = désynchronisée, 2 flashs = resynchronisée

// Rejoint le groupe : prend le réglage de la balle synchronisée entendue (la plus à jour)
void gestureRejoin(uint32_t now) {
  Peer *ref = nullptr;
  for (int i = 0; i < PEERS; i++) {
    Peer &q = peers[i];
    if (!q.valid || q.solo || (uint32_t)(now - q.lastRx) > 1000) continue;
    if (!ref) { ref = &q; continue; }
    int16_t d = (int16_t)(q.seq - ref->seq);
    if (d > 0 || (d == 0 && q.owner > ref->owner)) ref = &q;
  }
  if (ref) { syncSeq = ref->seq; syncOwner = ref->owner; applyState(ref->anim, ref->pal, ref->bri); }
  else { syncSeq = syncSeq + 1; syncOwner = syncMyId; }   // personne d'autre dans le groupe : notre réglage devient celui du groupe
}

// Ordre bolas reçu (3 = changer, geste à 2 boutons ; 6 = entrer, 7 = sortir, téléphone) : on le signale dans l'annonce (drapeau 8),
// puis on change de groupe 0,2 s plus tard. L'autre balle (celle qui a donné l'ordre) attend ce signal pour changer en même temps.
void bolasAcceptOrder(uint8_t kind) {
  if (gBsPend) return;                                // déjà en route (ordre répété)
  if ((kind == 6 && bolasOn) || (kind == 7 && !bolasOn)) return;
  gBsPend = true; gBsKind = kind;
  gBsAt = millis() + (uint32_t)BOLAS_ACK_MS;
  bolasAckUntil = gBsAt + 100;
  syncStartBurst();
}

// Réglage individuel (téléphone) : la balle se détache du groupe et prend ce réglage
void phoneSetSolo(uint8_t a, uint8_t p, uint8_t br) {
  if (bolasOn || a >= ANIM_COUNT || p >= PAL_COUNT || br >= 3) return;
  if (!syncSolo) { syncSolo = true; syncLog(L_SOLO, 0xFFFE, syncSeq); }
  applyState(a, p, br);
  syncLog(L_LOCAL, (uint16_t)((animPos << 8) | (palIdx << 4) | brightIdx), 0xFFFF);
  syncStartBurst();
}

void gestureExecute(uint8_t kind) {                   // kind 1 = se désynchroniser, 2 = rejoindre le groupe
  if (kind == 1 && !syncSolo) {
    syncSolo = true;
    syncLog(L_SOLO, gPartner, syncSeq);
    syncStartBurst();
    gestureFlash(1);
#if GESTURE_NEXT_MODE
    setAnimation((animPos + 1) % animCount());         // comme un appui court normal : la balle prend tout de suite une autre apparence
    syncLog(L_LOCAL, (uint16_t)((animPos << 8) | (palIdx << 4) | brightIdx), 0xFFFF);
#endif
  } else if (kind == 3 || kind == 6 || kind == 7) {
    bolasAcceptOrder(kind);                           // 2 boutons tête en bas : entrée dans le mode bolas, ou retour au jonglage (avec accusé de réception)
  } else if (kind == 4) {
    gestureFlash(3);                                  // repérage depuis le téléphone : 3 flashs blancs
  } else if (kind == 2 && syncSolo) {
    syncSolo = false; kSeen = false;
    gestureRejoin(millis());
    syncLog(L_REJOIN, gPartner, syncSeq);
    syncStartBurst();
    gestureFlash(2);
  }
}

// Traite un paquet reçu d'une autre balle
void syncHandle(const struct RxPkt &pk) {
  const uint8_t *d = pk.d;
  uint16_t s = (uint16_t)(d[5] | (d[6] << 8)), o = (uint16_t)(d[7] | (d[8] << 8));
  uint8_t a = d[9], p = d[10], br = d[11], cmd = d[12];
  uint16_t id = (uint16_t)(d[13] | (d[14] << 8));
  uint8_t fl = d[15], gc = d[16], gk = d[19];
  uint16_t gt = (uint16_t)(d[17] | (d[18] << 8));
  if (id == syncMyId || a >= animCount() || p >= PAL_COUNT || br >= 3 || gameOn) return;
#if SYNC_SLEEP_ALL
  if (cmd == 1) {                                     // ordre "tout le monde en veille" : suivi par TOUTES les balles, même désynchronisées
    if ((uint32_t)(millis() - syncBootMs) < (uint32_t)SYNC_SLEEP_IGNORE_MS) return;   // ordre périmé : on vient de démarrer
    syncSleepCmd = true;
    syncLog(L_SLEEP, id, 0);
    syncStartBurst();                                 // on le relaie pendant les flashs rouges
#if DEBUG_SERIAL
    if (Serial) Serial.println("SYNC : ordre de veille recu");
#endif
    goToSleep();                                      // ne revient pas
    return;
  }
#else
  (void)cmd;
#endif
  bool isNew;
  Peer *pr = peerGet(id, pk.ms, &isNew);
  bool wasDown = pr->down;
  pr->lastRx = pk.ms; pr->solo = (fl & 1) != 0; pr->down = (fl & 2) != 0; pr->downZone = (fl & 4) != 0; pr->ack = (fl & 8) != 0;
  pr->rssi = isNew ? pk.rssi : (int8_t)((pr->rssi * 3 + pk.rssi) / 4);     // puissance du signal (moyenne glissante)
  pr->cnt++;
  pr->seq = s; pr->owner = o; pr->anim = a; pr->pal = p; pr->bri = br; pr->batt = d[24];
  if (pr->down && (isNew || !wasDown)) { pr->downSince = pk.ms; pr->consumed = false; }   // nouvel appui de cette balle
#if GESTURE_ACTIVE
  if (isNew) pr->cmdCtr = gc;                         // on part de son compteur actuel : pas d'ancien ordre rejoué
  else if (gc != pr->cmdCtr) {                        // nouvel ordre annoncé par cette balle
    pr->cmdCtr = gc;
    if (gk & 0x80) {                                  // ordre du téléphone (V38) : adressé à une balle précise, sans condition de bouton
      if (gt == syncMyId || gt == 0xFFFF) {
        uint8_t kk = (uint8_t)(gk & 0x7F);
        if (kk == 5) phoneSetSolo((uint8_t)(d[20] & 0x0F), (uint8_t)(d[20] >> 4), d[21]);
        else gestureExecute(kk);
      }
    } else {
    // L'ordre peut arriver dans le même paquet que l'annonce "bouton enfoncé" de l'arbitre, avant que notre propre
    // détection (gestureTick) ait tourné : on accepte donc aussi si notre bouton est enfoncé en même temps que le sien.
    bool concerned = (gMatched && gPartner == id && (uint32_t)(pk.ms - gMatchedAt) < 3500)
                     || (btnDown && !gestConsumed && pr->down);
    if (id > syncMyId && concerned && (gt == syncMyId || gt == 0xFFFF)) {
      gMatched = false;
      gestConsumed = true;                            // cet appui a servi au geste (ni mode, ni veille)
      pr->consumed = true;
      gestureExecute(gk);
    } else if (id > syncMyId && concerned) {          // l'ordre ne me concerne pas (c'est l'autre balle qui change) : j'ai juste servi au geste
      gMatched = false;
      gestConsumed = true;
      pr->consumed = true;
    }
    }
  }
#else
  (void)gc; (void)gt; (void)gk;
#endif
  if (!syncSolo && !(fl & 1)) {                       // V44 : événements de l'effet Synchro (suivis dans tous les effets, pour rester à jour)
    uint8_t rc = d[22], ri = d[23];
    if (ri >= 5) ri = 0;
    if (!kSeen || (int8_t)(rc - kCtr) > 0) {          // compteur plus récent que le nôtre (ou premier entendu)
      bool chg = (rc != kCtr || ri != kIdx);
      kSeen = true; kCtr = rc; kIdx = ri;
      if (chg && anim == ANIM_SYNCCOL && !bolasOn) {
        synccolShow(millis());                        // la couleur change tout de suite, sans attendre le prochain tour de boucle
        syncStartBurst(true);                         // et on relaie aussitôt : une balle qui n'a pas entendu l'émettrice a une 2e chance
        kKickLeft = SYNCCOL_KICKS; kKickAt = millis() + (uint32_t)SYNCCOL_KICK_MS;
      }
    }
  }
  if (syncSolo || (fl & 1)) return;                   // désynchronisée (nous ou l'émettrice) : on ne suit pas son réglage
  int16_t dd = (int16_t)(s - syncSeq);
  if (dd == 0 && o == syncOwner) {                    // même réglage (même compteur, même auteur) : doit être identique au nôtre
    if (a != animPos || p != palIdx || br != brightIdx) {   // sinon on s'est écarté du groupe : on se répare
      syncLog(L_REPAIR, id, (uint16_t)((animPos << 8) | (palIdx << 4) | brightIdx));
      applyState(a, p, br);
    }
    return;
  }
  if (!(dd > 0 || (dd == 0 && o > syncOwner))) return;   // pas plus récent que ce que nous avons
  syncSeq = s; syncOwner = o;
  syncLog(L_ADOPT, id, s);
  applyState(a, p, br);
  syncStartBurst(true);                               // on relaie le même réglage (même compteur, même émetteur), en rapide aussi
#if DEBUG_SERIAL
  if (Serial) {
    Serial.print("SYNC : reglage recu (compteur "); Serial.print((unsigned long)s);
    Serial.print(") : animation "); Serial.print(a + 1);
    Serial.print(", gamme "); Serial.print(PAL_NAME[p]);
    Serial.print(", luminosite "); Serial.println(br + 1);
  }
#endif
}

const char *syncLogName(uint8_t c) {
  switch (c) {
    case L_BOOT: return "demarrage";            case L_LOCAL: return "changement LOCAL (a=anim/gamme/lum, b=compteur, FFFF=balle desynchronisee)";
    case L_ADOPT: return "reglage RECU de";     case L_REPAIR: return "REPARATION (ecart avec le groupe) avec";
    case L_MATCH: return "geste 2 boutons avec"; case L_SOLO: return "DESYNCHRONISEE (geste avec)";
    case L_REJOIN: return "RESYNCHRONISEE (geste avec)"; case L_SCANRST: return "ecoute Bluetooth RELANCEE";
    case L_ADVRST: return "annonce Bluetooth RELANCEE"; case L_SLEEP: return "ordre de veille recu de";
    case L_SLEEPOUT: return "ordre de veille donne"; case L_GAME: return "JEU lance (a=partie, b=role 0-3 joueur, 4 temoin)";
    case L_GAMEEND: return "JEU termine (a=score equipe A, b=score equipe B)"; case L_BOLAS: return "MODE BOLAS (a=1 entree, 0 sortie)"; case L_PHONE: return "TELEPHONE (a=1 connecte, 0 deconnecte)"; default: return "?";
  }
}
void syncDump() {                                     // lettre  l  : journal des derniers événements
#if SYNC_LOG
  if (!Serial) return;
  Serial.println("--- JOURNAL (le plus ancien en premier) ---");
  uint8_t first = (uint8_t)((logHead + 32 - logCount) % 32);
  for (uint8_t i = 0; i < logCount; i++) {
    LogEnt &e = logBuf[(first + i) % 32];
    Serial.print((unsigned long)e.ms); Serial.print(" ms  "); Serial.print(syncLogName(e.code));
    Serial.print("  a=0x"); Serial.print((unsigned long)e.a, HEX); Serial.print(" b=0x"); Serial.println((unsigned long)e.b, HEX);
  }
  Serial.println("--- fin ---");
#endif
}
void syncStats() {                                    // lettre  s  : statistiques
  if (!Serial) return;
  Serial.print("Balle 0x"); Serial.print((unsigned long)syncMyId, HEX);
  Serial.print(syncSolo ? "  DESYNCHRONISEE" : "  synchronisee");
  Serial.print("  compteur "); Serial.print((unsigned long)syncSeq);
  Serial.print("  anim "); Serial.print(animPos + 1); Serial.print(" gamme "); Serial.print(palIdx); Serial.print(" lum "); Serial.println(brightIdx + 1);
  Serial.print("Annonces recues "); Serial.print((unsigned long)scanReports);
  Serial.print(", doublons filtres "); Serial.print((unsigned long)scanDup);
  Serial.print(", perdues (file pleine) "); Serial.print((unsigned long)scanDrop);
  Serial.print(", relances ecoute "); Serial.print((unsigned long)scanRestarts);
  Serial.print(", relances annonce "); Serial.print((unsigned long)advRestarts);
  Serial.print(", ecart max de la boucle "); Serial.print((unsigned long)pollMaxGap); Serial.println(" ms");
  uint32_t now = millis();
  for (int i = 0; i < PEERS; i++) {
    if (!peers[i].valid) continue;
    Serial.print("  autre balle 0x"); Serial.print((unsigned long)peers[i].id, HEX);
    Serial.print(peers[i].solo ? " DESYNC" : " sync");
    Serial.print("  signal "); Serial.print((int)peers[i].rssi); Serial.print(" dBm");
    Serial.print("  derniere annonce il y a "); Serial.print((unsigned long)(now - peers[i].lastRx)); Serial.print(" ms");
    Serial.print("  recues "); Serial.println((unsigned long)peers[i].cnt);
  }
  pollMaxGap = 0;
}

// À appeler souvent (loop) : traite les annonces reçues
void syncPoll() {
  uint32_t nowp = millis();
  if (pollLast && (uint32_t)(nowp - pollLast) > pollMaxGap) pollMaxGap = nowp - pollLast;
  pollLast = nowp;
  if (syncBurst && (int32_t)(nowp - syncBurstEnd) >= 0) {   // fin des annonces rapides : retour au rythme de repos
    syncBurst = false;
    syncAdvertise();
  }
  if (!syncOn) return;
  if (!gameOn && battByte() != advBatt && (uint32_t)(nowp - advBattMs) >= 3000) { advBattMs = nowp; syncAdvertise(); }   // V45 : le niveau de batterie change : annonce rafraîchie
  if (kKickLeft && (int32_t)(nowp - kKickAt) >= 0) {   // V44 : relance rapide de l'annonce (événement Synchro)
    kKickLeft--; kKickAt = nowp + (uint32_t)SYNCCOL_KICK_MS;
    if (!gameOn) syncAdvertise();
  }
  // chien de garde : écoute et annonce relancées si elles se sont arrêtées sans qu'on le sache
  if (bleScanning && (scanResumeFail || (uint32_t)(nowp - scanLastCb) > (uint32_t)SYNC_WATCHDOG_MS)) {
    if (scanHeard || scanResumeFail) syncLog(L_SCANRST, scanResumeFail ? 1 : 0, 0);
    scanHeard = false; scanResumeFail = false; scanLastCb = nowp; scanRestarts++;
    Bluefruit.Scanner.stop();
    Bluefruit.Scanner.start(0);
  }
  if ((uint32_t)(nowp - wdCheckMs) > 1000) {
    wdCheckMs = nowp;
    if (!Bluefruit.Advertising.isRunning()) { syncLog(L_ADVRST); advRestarts++; syncAdvertise(); }
  }
  while (rxTail != rxHead) {
    RxPkt pk = rxRing[rxTail];
    __sync_synchronize();
    rxTail = (uint8_t)((rxTail + 1) % RX_RING);
    grpRxMs = pk.ms;                                  // (le scanner ne laisse passer que mon groupe)
    if (pk.d[3] == 'M') gameHandle(pk); else if (pk.d[3] == 'R') reflexHandle(pk); else if (pk.d[3] == 'S') simonHandle(pk); else syncHandle(pk);
  }
  phoneTick(nowp);                                    // commandes du téléphone (si connecté)
  if (Serial && Serial.available()) {                 // commandes de diagnostic sur le port série
    int c = Serial.read();
    if (c == 'l' || c == 'L') syncDump();
    else if (c == 's' || c == 'S') syncStats();
  }
}

// Mon bouton vient d'être enfoncé ou relâché : on l'annonce tout de suite aux autres balles
void syncButtonEdge() {
#if GESTURE_ACTIVE
  if (syncOn && !gameOn) syncStartBurst();
#endif
}

// Nombre de boutons enfoncés en ce moment (le mien + ceux annoncés par les autres balles)
int downCount(uint32_t now) {
  int n = btnDown ? 1 : 0;
  for (int i = 0; i < PEERS; i++)
    if (peers[i].valid && peers[i].down && (uint32_t)(now - peers[i].lastRx) < (uint32_t)GAME_DOWN_STALE_MS) n++;
  return n;
}
int downZoneCount(uint32_t now) {                     // combien d'AUTRES balles ont leur bouton enfoncé, tête en bas ?
  int n = 0;
  for (int i = 0; i < PEERS; i++)
    if (peers[i].valid && peers[i].down && peers[i].downZone && (uint32_t)(now - peers[i].lastRx) < (uint32_t)GAME_DOWN_STALE_MS) n++;
  return n;
}
bool simonOrientation(uint32_t now) { return SIMON_ACTIVE && btnInDownZone && downZoneCount(now) == 4; }   // les 5 boutons enfoncés, les 5 balles tête en bas
uint32_t smTrigSince = 0;
bool gPending = false;                                // décision de geste en attente (arbitre)
bool gBolasPend = false;                              // changement de groupe radio (mode bolas) en attente chez l'arbitre
uint32_t gBolasAt = 0, gBolasRetryAt = 0;
uint16_t gOrdPartner = 0;                             // l'autre balle dont on attend l'accusé de réception (0 = personne)
bool gBolasAcked = false;
uint8_t gBolasTries = 0;
uint32_t gPendAt = 0, gTrigSince = 0, gTrigNextOk = 0, rTrigSince = 0;
uint8_t gPendKind = 0;
uint16_t gPendTgt = 0;

void gesturePublish(uint8_t kind, uint16_t tgt) {     // l'arbitre annonce sa décision (et l'exécute s'il est concerné)
  gCmdCtr = (uint8_t)(gCmdCtr + 1); gTarget = tgt; gKind = kind; gArgA = 0; gArgB = 0;
  gMatched = false;
  if (kind == 3) {                                    // l'autre balle reçoit l'ordre et le confirme, puis nous changeons de groupe en même temps qu'elle
    uint32_t t = millis();
    gBolasPend = true; gOrdPartner = gPartner; gBolasAcked = false; gBolasTries = 0;
    gBolasRetryAt = t + (uint32_t)BOLAS_RETRY_MS; gBolasAt = t + (uint32_t)BOLAS_WAIT_MS;
    syncStartBurst();
    return;
  }
  if (tgt == syncMyId || tgt == 0xFFFF) gestureExecute(kind);              // (publie aussi l'ordre dans l'annonce)
  else syncStartBurst();
}

// Mon bouton est enfoncé : une autre balle a-t-elle son bouton enfoncé en même temps ?
void gestureTick() {
#if GESTURE_ACTIVE
  if (!syncOn || gameOn) return;
  uint32_t now = millis();
  if (gBsPend && (int32_t)(now - gBsAt) >= 0) { gBsPend = false; bolasToggle(); return; }   // j'ai reçu l'ordre bolas : je change de groupe
  if (gBolasPend) {                                   // j'ai donné l'ordre : j'attends l'accusé de l'autre balle (en répétant l'ordre si besoin)
    if (gOrdPartner && !gBolasAcked) {
      struct Peer *pp = peerFind(gOrdPartner);
      if (pp && pp->ack && (uint32_t)(now - pp->lastRx) < 400) { gBolasAcked = true; gBolasAt = now + (uint32_t)BOLAS_ACK_MS; }
      else if (gBolasTries < BOLAS_RETRIES && (int32_t)(now - gBolasRetryAt) >= 0) {
        gBolasTries++; gBolasRetryAt = now + (uint32_t)BOLAS_RETRY_MS;
        gCmdCtr = (uint8_t)(gCmdCtr + 1); syncStartBurst();          // même ordre, nouveau compteur : l'autre balle le revoit
      }
    }
    if ((int32_t)(now - gBolasAt) >= 0) {
      bool partnerHere = false;                       // pas d'accusé : l'autre balle est-elle encore là (donc n'a rien reçu) ?
      if (gOrdPartner && !gBolasAcked) { struct Peer *pp = peerFind(gOrdPartner); partnerHere = pp && (uint32_t)(now - pp->lastRx) < 500; }
      gBolasPend = false; gBolasAcked = false;
      if (partnerHere) { syncLog(L_BOLAS, 0xFFFF, 0); gestureFlashRgb(2, 255, 0, 0); return; }   // on annule (2 flashs rouges) : on recommence, au lieu de partir seule
      bolasToggle();
      return;
    }
  }
#if BOLAS_ACTIVE
  if (bolasOn && !gBsPend && !gBolasPend && !BOLAS_PHONE_LINKED && (uint32_t)(now - grpRxMs) > (uint32_t)BOLAS_ORPHAN_MS) {
    grpRxMs = now;
    bolasToggle();                                    // balle restée seule en bolas (ordre de sortie manqué) : retour au jonglage, 3 flashs blancs
    return;
  }
#endif
  int nd = downCount(now);
  if (nd >= 3) {                                      // 3 boutons ou plus : pas un geste à 2 boutons (peut être le début d'un jeu)
    gPending = false; gMatched = false;
    if (btnDown) gestConsumed = true;                 // et mon appui ne change rien au relâchement
  }
#if GAME_ACTIVE
  if (!bolasOn && !btnDown && nd == 4 && (int32_t)(now - gTrigNextOk) >= 0) {   // 4 boutons enfoncés sur 4 autres balles : je suis la balle témoin
    if (!gTrigSince) gTrigSince = now | 1u;
    else if ((uint32_t)(now - gTrigSince) >= (uint32_t)GAME_TRIGGER_HOLD_MS) { gTrigSince = 0; gameStartAsLeader(now); return; }
  } else gTrigSince = 0;
#endif
#if REFLEX_ACTIVE
  if (!bolasOn && btnDown && nd == 5 && !simonOrientation(now) && (int32_t)(now - gTrigNextOk) >= 0) {   // 5 boutons enfoncés (pas tous tête en bas) : la balle d'identifiant le plus grand lance la manche
    bool top = true;
    for (int i = 0; i < PEERS; i++)
      if (peers[i].valid && peers[i].down && peers[i].id > syncMyId && (uint32_t)(now - peers[i].lastRx) < (uint32_t)GAME_DOWN_STALE_MS) top = false;
    if (!top) rTrigSince = 0;
    else if (!rTrigSince) rTrigSince = now | 1u;
    else if ((uint32_t)(now - rTrigSince) >= (uint32_t)REFLEX_TRIGGER_HOLD_MS) { rTrigSince = 0; reflexStartAsLeader(now); return; }
  } else rTrigSince = 0;
#endif
#if SIMON_ACTIVE
  if (!bolasOn && btnDown && nd == 5 && simonOrientation(now) && (int32_t)(now - gTrigNextOk) >= 0) {   // 5 boutons enfoncés, 5 balles tête en bas : Simon
    bool top = true;
    for (int i = 0; i < PEERS; i++)
      if (peers[i].valid && peers[i].down && peers[i].id > syncMyId && (uint32_t)(now - peers[i].lastRx) < (uint32_t)GAME_DOWN_STALE_MS) top = false;
    if (!top) smTrigSince = 0;
    else if (!smTrigSince) smTrigSince = now | 1u;
    else if ((uint32_t)(now - smTrigSince) >= (uint32_t)SIMON_TRIGGER_HOLD_MS) { smTrigSince = 0; simonStartAsLeader(now); return; }
  } else smTrigSince = 0;
#endif
  if (gPending && (int32_t)(now - gPendAt) >= 0) { gPending = false; gesturePublish(gPendKind, gPendTgt); }
  if (!btnDown || gestConsumed) return;
  for (int i = 0; i < PEERS; i++) {
    Peer &pr = peers[i];
    if (!pr.valid || !pr.down || pr.consumed || (uint32_t)(now - pr.lastRx) > (uint32_t)GESTURE_STALE_MS) continue;
    gestConsumed = true;                              // les deux appuis sont "consommés" : ni changement de mode, ni veille
    pr.consumed = true;
    gMatched = true; gPartner = pr.id; gMatchedAt = now;
    syncLog(L_MATCH, pr.id, (uint16_t)(syncSolo ? 1 : 0) | (uint16_t)(pr.solo ? 2 : 0));
    if (syncMyId > pr.id) {                           // je suis l'arbitre (identifiant le plus grand des deux) : je décide pour les deux
      uint8_t kind; uint16_t tgt;
      if (BOLAS_ACTIVE && btnInDownZone && pr.downZone) { kind = 3; tgt = 0xFFFF; }   // 2 boutons enfoncés, balles tête en bas : mode bolas
      else if (!syncSolo && !pr.solo) {                    // deux balles synchronisées : celle qui a appuyé en dernier se désynchronise
        int32_t dt = (int32_t)(btnT - pr.downSince) + (int32_t)GESTURE_LAT_MS;   // > 0 : j'ai appuyé après l'autre
        kind = 1;
        tgt = (dt > (int32_t)GESTURE_TIE_MS) ? syncMyId : pr.id;               // (simultané : l'autre balle, d'identifiant plus petit)
      } else if (syncSolo && pr.solo) { kind = 2; tgt = 0xFFFF; }              // deux désynchronisées : les deux rejoignent le groupe
      else { kind = 2; tgt = syncSolo ? syncMyId : pr.id; }                     // une seule désynchronisée : elle rejoint le groupe
      gPending = true; gPendAt = now + (uint32_t)GESTURE_WAIT_MS; gPendKind = kind; gPendTgt = tgt;   // décision publiée après 0,2 s
    }
    break;
  }
#endif
}
// Appui long sur CETTE balle : on prévient les autres, puis goToSleep() (3 flashs rouges = ~0,7 s d'annonces)
void syncSleepAll() {
#if SYNC_SLEEP_ALL
  if (!syncOn) return;
  syncSeq = syncSeq + 1;
  syncOwner = syncMyId;
  syncSleepCmd = true;
  syncLog(L_SLEEPOUT);
  syncStartBurst();
#endif
}
// ============================ PILOTAGE PAR TÉLÉPHONE : COMMANDES ============================
#if PHONE_ACTIVE
void phoneSend(const char *s) {                       // met la ligne en file (elle part dans la boucle, au rythme que la pile Bluetooth accepte)
  if (!phoneConn) return;
  uint8_t nx = (uint8_t)((phOutTail + 1) % PH_OUT);
  if (nx == phOutHead) return;                        // file pleine : ligne perdue (la page redemande l'état toutes les secondes)
  strncpy(phOut[phOutTail], s, sizeof(phOut[0]) - 1); phOut[phOutTail][sizeof(phOut[0]) - 1] = 0;
  phOutTail = nx;
}
void phoneFlush(uint32_t now) {
  while (phOutHead != phOutTail && (uint32_t)(now - phSentAt[0]) >= 150) {
    bleuart.write((const uint8_t *)phOut[phOutHead], strlen(phOut[phOutHead]));
    phOutHead = (uint8_t)((phOutHead + 1) % PH_OUT);
    phSentAt[0] = phSentAt[1]; phSentAt[1] = now;
  }
}
static int phHexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}
static bool phHex4(const char *s, uint16_t *v) {
  uint16_t r = 0;
  for (int i = 0; i < 4; i++) { int h = phHexVal(s[i]); if (h < 0) return false; r = (uint16_t)((r << 4) | h); }
  *v = r;
  return true;
}
// Une ligne à la fois : la pile Bluetooth ne met que 3 notifications en attente par intervalle de connexion, les suivantes sont perdues.
void phoneStatus() { phLineIdx = 0; phLineAt = 0; }   // la prochaine ligne envoyée sera l'état de cette balle
void phoneLineTick(uint32_t now) {
  if ((uint32_t)(now - phLineAt) < (uint32_t)PHONE_LINE_MS || phOutHead != phOutTail) return;
  phLineAt = now;
  char b[32];
  if (phLineIdx > 0) {                                // k-ième balle entendue
    int k = 0;
    for (int i = 0; i < PEERS; i++) {
      if (!peers[i].valid || (uint32_t)(now - peers[i].lastRx) > (uint32_t)PHONE_PEER_MS) continue;
      if (++k == (int)phLineIdx) {
        int r = peers[i].rssi < 0 ? -peers[i].rssi : peers[i].rssi;
        snprintf(b, sizeof(b), "P%04X,%u,%d,%u,%u,%u,%02X\n", (unsigned)peers[i].id, (unsigned)(peers[i].solo ? 1 : 0), r,
                 (unsigned)peers[i].anim, (unsigned)peers[i].pal, (unsigned)peers[i].bri, (unsigned)peers[i].batt);
        phoneSend(b);
        phLineIdx++;
        return;
      }
    }
    for (int i = 0; i < 6; i++) {                     // V45 : balles en charge entendues : ligne C<id>,<|rssi|>,<batterie>
      if (!cpeers[i].ms || (uint32_t)(now - cpeers[i].ms) > (uint32_t)PHONE_PEER_MS) continue;
      if (++k == (int)phLineIdx) {
        int r = cpeers[i].rssi < 0 ? -cpeers[i].rssi : cpeers[i].rssi;
        snprintf(b, sizeof(b), "C%04X,%d,%02X\n", (unsigned)cpeers[i].id, r, (unsigned)cpeers[i].batt);
        phoneSend(b);
        phLineIdx++;
        return;
      }
    }
    phLineIdx = 0;                                    // fin du tour : on repart de l'état de cette balle
  }
  uint16_t fl = (uint16_t)((syncSolo ? 1 : 0) | (bolasOn ? 2 : 0) | ((gameOn && gameKind == 0) ? 4 : 0) | ((gameOn && gameKind == 1) ? 8 : 0) | ((gameOn && gameKind == 2) ? 16 : 0) |
                           ((phJoinFailMs && (uint32_t)(now - phJoinFailMs) < 25000UL) ? (32 | (phJoinFailN << 6)) : 0) |   // 32 = jeu annulé, bits 6-8 = balles qui ont répondu
                           (chargeSyncOn ? 0x200 : 0));                                                                          // 0x200 = cette balle est en mode charge
  snprintf(b, sizeof(b), "S%04X,%u,%u,%u,%X,%u,%02X\n", (unsigned)syncMyId, (unsigned)animPos, (unsigned)palIdx, (unsigned)brightIdx, (unsigned)fl, (unsigned)animCount(), (unsigned)battByte());
  phoneSend(b);
  phLineIdx = 1;
}
// Ordre adressé à une autre balle (même champ que les ordres de geste, avec le bit 0x80 : "ordre du téléphone", sans condition de bouton)
void phoneOrder(uint16_t id, uint8_t kind, uint8_t a, uint8_t b) {
  gCmdCtr = (uint8_t)(gCmdCtr + 1); gTarget = id; gKind = (uint8_t)(0x80 | kind); gArgA = a; gArgB = b;
  syncStartBurst();
}
bool phoneEnqueue(uint16_t id, uint8_t kind, uint8_t a, uint8_t b) {
  uint8_t nx = (uint8_t)((phQTail + 1) % PH_Q);
  if (nx == phQHead) return false;
  phQ[phQTail].id = id; phQ[phQTail].kind = kind; phQ[phQTail].a = a; phQ[phQTail].b = b;
  phQTail = nx;
  return true;
}
int phonePeersHeard(uint16_t *ids) {                  // balles entendues depuis moins de PHONE_PEER_MS (liste de la page)
  uint32_t now = millis();
  int n = 0;
  for (int i = 0; i < PEERS; i++)
    if (peers[i].valid && (uint32_t)(now - peers[i].lastRx) < (uint32_t)PHONE_PEER_MS) ids[n++] = peers[i].id;
  return n;
}
bool phonePeerKnown(uint16_t id) {
  uint16_t ids[PEERS];
  int n = phonePeersHeard(ids);
  for (int i = 0; i < n; i++) if (ids[i] == id) return true;
  return false;
}
// Prépare l'entrée (ou la sortie) du mode bolas : un ordre par autre balle concernée, puis cette balle change de groupe en dernier
void phonePlanBolas(const uint16_t *ids, int n, bool self, uint8_t kind) {   // kind 6 = entrer, 7 = sortir
  phQHead = phQTail = 0; phWait = false; phQAt = millis();
  for (int i = 0; i < n && i < 2; i++) phoneEnqueue(ids[i], kind, 0, 0);
  phSelfBolas = self;
}

void phoneExec(const char *c) {
  char k = c[0];
  uint32_t now = millis();
  (void)now;
  if (k == '?') { phoneStatus(); return; }
  if (k == 'Z') {
    phoneSend("O\n");
    syncSleepAll();
    goToSleep();                                      // ne revient pas
    return;
  }
  if (gameOn) { phoneSend("!busy\n"); return; }
  if (k == 'A' || k == 'P' || k == 'L') {
    int v = phHexVal(c[1]);                           // V46 : chiffre hexadécimal (A = 10e effet) : plus de 10 effets
    int lim = (k == 'A') ? (int)animCount() : (k == 'P') ? (int)PAL_COUNT : 3;
    if (v < 0 || v >= lim || c[2] != 0) { phoneSend("!arg\n"); return; }
    if (k == 'A') setAnimation((uint8_t)v);
    else if (k == 'P') { palIdx = (uint8_t)v; solidInit = false; needShow = true; }
    else { brightIdx = (uint8_t)v; applyLevel(); needShow = true; }
    syncLocalChanged();                               // le groupe suit (comme après un appui sur le bouton)
    phoneSend("O\n"); phoneStatus();
    return;
  }
  if (k == 'J') {                                     // J = cette balle rejoint le groupe ; J<id> = la balle désignée
    uint16_t id = syncMyId;
    if (c[1] != 0 && !phHex4(c + 1, &id)) { phoneSend("!arg\n"); return; }
    if (id == syncMyId) { if (syncSolo) gestureExecute(2); }
    else {
      if (!phonePeerKnown(id)) { phoneSend("!peer\n"); return; }
      if (!phoneEnqueue(id, 2, 0, 0)) { phoneSend("!full\n"); return; }
    }
    phoneSend("O\n"); phoneStatus();
    return;
  }
  if (k == 'X') {                                     // X<id><anim hexa><gamme><lum> : réglage individuel (la balle se détache du groupe)
    uint16_t id;
    if (!phHex4(c + 1, &id) || c[5] == 0 || c[6] == 0 || c[7] == 0 || c[8] != 0) { phoneSend("!arg\n"); return; }
    int a = phHexVal(c[5]), p = c[6] - '0', b = c[7] - '0';
    if (a < 0 || a >= (int)ANIM_COUNT || p < 0 || p >= (int)PAL_COUNT || b < 0 || b >= 3) { phoneSend("!arg\n"); return; }
    if (id == syncMyId) {
      if (bolasOn) { phoneSend("!bolas\n"); return; }
      phoneSetSolo((uint8_t)a, (uint8_t)p, (uint8_t)b);
    } else {
      if (!phonePeerKnown(id)) { phoneSend("!peer\n"); return; }
      if (!phoneEnqueue(id, 5, (uint8_t)(a | (p << 4)), (uint8_t)b)) { phoneSend("!full\n"); return; }
    }
    phoneSend("O\n"); phoneStatus();
    return;
  }
  if (k == 'I') {
    uint16_t id;
    if (!phHex4(c + 1, &id)) { phoneSend("!arg\n"); return; }
    phoneSend("O\n");
    if (id == syncMyId) gestureFlash(3);
    else if (!phoneEnqueue(id, 4, 0, 0)) { phoneSend("!full\n"); return; }
    return;
  }
  if (k == 'G') {
#if GAME_ACTIVE
    if (bolasOn) { phoneSend("!bolas\n"); return; }
    int nf = 0;
    if (gameStartFromPhone(now, &nf)) { phoneSend("O\n"); phoneStatus(); }   // V47 : le téléphone reste connecté (comme en V44)
    else { char b[16]; snprintf(b, sizeof(b), "!need4,%d\n", nf); phoneSend(b); }
#else
    phoneSend("!off\n");
#endif
    return;
  }
  if (k == 'R') {
#if REFLEX_ACTIVE
    if (bolasOn) { phoneSend("!bolas\n"); return; }
    int nf = 0;
    if (reflexStartFromPhone(now, &nf)) { phoneSend("O\n"); }     // V47 : le téléphone est déconnecté quand les 4 autres balles ont répondu (comme en V44)
    else { char b[16]; snprintf(b, sizeof(b), "!need4,%d\n", nf); phoneSend(b); }
#else
    phoneSend("!off\n");
#endif
    return;
  }
  if (k == 'M') {
#if SIMON_ACTIVE
    if (bolasOn) { phoneSend("!bolas\n"); return; }
    int nf = 0;
    if (simonStartFromPhone(now, &nf)) { phoneSend("O\n"); phoneStatus(); }   // V47 : idem 6-7
    else { char b[16]; snprintf(b, sizeof(b), "!need4,%d\n", nf); phoneSend(b); }
#else
    phoneSend("!off\n");
#endif
    return;
  }
  if (k == 'B') {
#if BOLAS_ACTIVE
    uint16_t a, b;
    if (!phHex4(c + 1, &a) || !phHex4(c + 5, &b) || a == b) { phoneSend("!arg\n"); return; }
    if (bolasOn) { phoneSend("!bolas\n"); return; }
    if ((a != syncMyId && !phonePeerKnown(a)) || (b != syncMyId && !phonePeerKnown(b))) { phoneSend("!peer\n"); return; }
    uint16_t ids[2] = {a, b};
    uint16_t others[2]; int n = 0; bool self = false;
    for (int i = 0; i < 2; i++) { if (ids[i] == syncMyId) self = true; else others[n++] = ids[i]; }
    phonePlanBolas(others, n, self, 6);
    phoneSend("O\n");
#else
    phoneSend("!off\n");
#endif
    return;
  }
  if (k == 'E') {
#if BOLAS_ACTIVE
    if (!bolasOn) { phoneSend("!nobolas\n"); return; }
    uint16_t ids[PEERS];
    int n = phonePeersHeard(ids);
    if (n > 2) n = 2;
    phonePlanBolas(ids, n, true, 7);
    phoneSend("O\n");
#else
    phoneSend("!off\n");
#endif
    return;
  }
  phoneSend("!cmd\n");
}

void phoneTick(uint32_t now) {
  if (phoneEvt) {                                     // connexion ou déconnexion : on change le type d'annonce
    phoneEvt = false;
    phRxHead = phRxTail = 0; phCmdLen = 0; phKick = false; phOutHead = phOutTail = 0;
    // V42 : la file d'ordres (bolas, réglages individuels) n'est PAS vidée : un plan commencé va jusqu'au bout même si le téléphone se déconnecte
    syncLog(L_PHONE, phoneConn ? 1 : 0, 0);
    syncAdvertise();
    phoneStatus();
  }
  while (phoneConn && phRxTail != phRxHead) {
    char ch = (char)phRx[phRxTail];
    phRxTail = (uint8_t)((phRxTail + 1) & 127);
    if (ch == '\n' || ch == '\r') {
      if (phCmdLen > 0) { phCmd[phCmdLen] = 0; phCmdLen = 0; phoneExec(phCmd); }
    } else if (phCmdLen < sizeof(phCmd) - 1) phCmd[phCmdLen++] = ch;
  }
  if (phWait) {                                       // un ordre bolas est parti : accusé de réception de la balle visée ?
    struct Peer *pp = peerFind(phCur.id);
    bool acked = pp && pp->ack && (uint32_t)(now - pp->lastRx) < 400;
    if (!acked && (uint32_t)(now - phWaitSince) > (uint32_t)BOLAS_WAIT_MS && pp && (uint32_t)(now - pp->lastRx) < 500) {
      phWait = false; phQHead = phQTail = 0; phSelfBolas = false;   // la balle visée est encore là et n'a rien reçu : on annule tout
      phoneSend("!ack\n");
    }
    else if (acked || (uint32_t)(now - phWaitSince) > (uint32_t)BOLAS_WAIT_MS) { phWait = false; phQAt = now + 100; }
    else if (phWaitTries < BOLAS_RETRIES && (int32_t)(now - phWaitRetry) >= 0) {
      phWaitTries++; phWaitRetry = now + (uint32_t)BOLAS_RETRY_MS;
      phoneOrder(phCur.id, phCur.kind, phCur.a, phCur.b);      // même ordre, nouveau compteur
    }
  } else if (phQHead != phQTail && (int32_t)(now - phQAt) >= 0) {   // ordre suivant
    phCur = phQ[phQHead]; phQHead = (uint8_t)((phQHead + 1) % PH_Q);
    phoneOrder(phCur.id, phCur.kind, phCur.a, phCur.b);
    if (phCur.kind == 6 || phCur.kind == 7) { phWait = true; phWaitSince = now; phWaitRetry = now + (uint32_t)BOLAS_RETRY_MS; phWaitTries = 0; }
    else phQAt = now + (uint32_t)PHONE_ORDER_GAP_MS;
  }
  if (!phWait && phQHead == phQTail && phSelfBolas) {  // les autres balles ont changé : cette balle change en dernier
    phSelfBolas = false;
    gBolasPend = true; gOrdPartner = 0; gBolasAcked = false; gBolasAt = now + (uint32_t)BOLAS_SWITCH_MS;
  }
  if (phKick && phoneConn && (int32_t)(now - phKickAt) >= 0) {
    phKick = false;
    BLEConnection *cn = Bluefruit.Connection(phoneHdl);
    if (cn) cn->disconnect();
  }
  if (phoneConn) { phoneLineTick(now); phoneFlush(now); }
}

// V45 : pendant le mode charge, le téléphone peut se connecter à une balle : il reçoit son niveau de batterie et celui des autres balles en charge (lignes S puis C).
// Tout ordre est refusé (« !charge »), sauf « ? » (état).
void phoneChargeTick(uint32_t now) {
  if (phoneEvt) {
    phoneEvt = false;
    phRxHead = phRxTail = 0; phCmdLen = 0; phKick = false; phOutHead = phOutTail = 0;
    phoneStatus();
  }
  while (phoneConn && phRxTail != phRxHead) {
    char ch = (char)phRx[phRxTail];
    phRxTail = (uint8_t)((phRxTail + 1) & 127);
    if (ch == '\n' || ch == '\r') {
      if (phCmdLen > 0) { phCmd[phCmdLen] = 0; if (phCmd[0] == '?') phoneStatus(); else phoneSend("!charge\n"); phCmdLen = 0; }
    } else if (phCmdLen < sizeof(phCmd) - 1) phCmd[phCmdLen++] = ch;
  }
  if (phoneConn) { phoneLineTick(now); phoneFlush(now); }
}
#else
void phoneTick(uint32_t) {}
void phoneChargeTick(uint32_t) {}
#endif

void syncStop() {
  if (!bleReady) return;
  if (bleScanning) { Bluefruit.Scanner.stop(); bleScanning = false; }
  Bluefruit.Advertising.stop();
}

// ============================ JEUX ============================
// Les jeux sont à part des animations de jonglage : pendant une partie, le jeu prend les LED (gameStep remplace
// renderJuggling) et le Bluetooth (annonces de type 'M'), puis rend la main : la balle retrouve son animation.
//
// ---- JEU "6-7" (5 balles : 2 joueurs x 2 balles, + 1 balle témoin) ----
//  Déclenchement : 4 boutons enfoncés en même temps. La balle dont le bouton n'est PAS enfoncé devient le
//  maître du jeu (la "balle témoin") : elle donne les rôles et l'horloge. Les 4 autres balles forment
//  l'équipe A (2 balles) et l'équipe B (2 balles), chacune d'une couleur ; la témoin prend une 3e couleur.
//  Déroulement (horloge du maître, identique sur toutes les balles à ~30 ms près) :
//    couleurs (GAME_LOBBY_MS) -> compte à rebours 3-2-1 (3 clignotements, puis 2, puis 1) -> 10 s de jeu
//    (la témoin fait un "tic" par seconde ; une balle de joueur flashe à chaque mouvement validé) ->
//    résultat (la témoin prend la couleur du gagnant, ou alterne les deux couleurs en cas d'égalité).
//  Un mouvement = le point bas du balancement de la main (pic d'accélération verticale vers le haut).
//  Il est VALIDÉ si l'autre balle du même joueur a bougé entre-temps, environ une demi-période plus tôt
//  (mains en alternance) : deux mains qui montent ensemble, ou une main seule, ne comptent pas.
//  Score d'un joueur = nombre de mouvements validés de ses 2 balles (1 "6-7" = 2 mouvements).
enum { GR_A1 = 0, GR_A2 = 1, GR_B1 = 2, GR_B2 = 3, GR_W = 4, GAME_ROLES = 5 };
struct GamePeer { uint8_t evt, valid; bool seen; uint32_t evtMs, evtPrevMs, rx; };
const uint8_t GAME_COL[3][3] = { GAME_COLOR_A, GAME_COLOR_B, GAME_COLOR_W };
uint16_t gRoles[GAME_ROLES];
int8_t gRole = -1;
uint8_t gGameId = 0, gLastGameId = 0, gWinner = 0;    // gWinner : 0 inconnu, 1 = équipe A, 2 = équipe B, 3 = égalité
uint32_t gT0 = 0, gEndedMs = 0, gLeaderRx = 0, gAdvMs = 0;
uint16_t gLastElapsed = 0xFFFF;
GamePeer gPeer[GAME_ROLES];
uint8_t gEvt = 0, gValid = 0;                         // mouvements détectés / validés sur CETTE balle
uint32_t gEvtMs = 0, gPrevEvtMs = 0, gPendEvalAt = 0, gFlashUntil = 0, gLockUntil = 0, gPeakT = 0, gShownKey = 0xFFFFFFFFu;
bool gPendEval = false, gArmed = false, gRearm = true;
bool gAbort = false, gJoinChecked = false;            // V42 : partie annulée (les 4 joueurs n'ont pas répondu)
uint32_t gAbortAt = 0;
float gAv = 0, gDc = 0, gPeak = 0;                    // accélération verticale filtrée (g), sa moyenne lente, et pic en cours

int8_t gameRoleOf(uint16_t id) {
  for (int i = 0; i < GAME_ROLES; i++) if (gRoles[i] == id) return (int8_t)i;
  return -1;
}
void gameRoleCol(int8_t role, uint8_t c[3]) {
  const uint8_t *s = GAME_COL[role < 2 ? 0 : (role < 4 ? 1 : 2)];
  c[0] = s[0]; c[1] = s[1]; c[2] = s[2];
}
uint16_t gameScore(uint8_t team) {                    // mouvements validés de l'équipe 0 (A) ou 1 (B)
  uint16_t sc = 0;
  for (int r = team * 2; r < team * 2 + 2; r++) sc += (r == gRole) ? gValid : gPeer[r].valid;
  return sc;
}
uint8_t gameWinner() {
  uint16_t a = gameScore(0), b = gameScore(1);
  if (a >= b + 2) return 1;                          // il faut au moins un 6-7 complet (2 mouvements) d'avance, sinon égalité
  if (b >= a + 2) return 2;
  return 3;
}

// Annonce du jeu (type 'M') : maître = rôles + horloge + gagnant ; joueur = compteurs de mouvements
uint8_t gameFillPacket(uint8_t *d) {
  bool leader = (gRole == GR_W);
  uint16_t el = leader ? (uint16_t)(millis() - gT0) : 0xFFFF;
  d[0] = 0xFF; d[1] = 0xFF; d[2] = 'J'; d[3] = 'M'; d[4] = syncGroup;
  d[5] = (uint8_t)(syncMyId & 0xFF); d[6] = (uint8_t)(syncMyId >> 8);
  d[7] = gGameId;
  d[8] = (uint8_t)(el & 0xFF); d[9] = (uint8_t)(el >> 8);
  d[10] = (uint8_t)((leader ? 1 : 0) | ((gWinner & 3) << 1) | (syncSleepCmd ? 8 : 0) | (gAbort ? 16 : 0));
  for (int i = 0; i < GAME_ROLES; i++) {
    uint16_t v = leader ? gRoles[i] : 0;
    d[11 + 2 * i] = (uint8_t)(v & 0xFF); d[12 + 2 * i] = (uint8_t)(v >> 8);
  }
  uint32_t age = gEvt ? (uint32_t)(millis() - gEvtMs) : 255;     // âge du dernier mouvement : le récepteur retrouve l'instant exact du mouvement
  d[21] = gEvt; d[22] = gValid; d[23] = (uint8_t)(age > 255 ? 255 : age);
  return GAME_LEN;
}

void gameShow(uint8_t r, uint8_t g, uint8_t b, uint8_t level) {   // n'envoie à la bande que si l'affichage change
  uint32_t key = ((uint32_t)level << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
  if (key == gShownKey) return;
  gShownKey = key;
  setStripLevel(level);
  fillAll(r, g, b);
  stripShow();
}

// V42 : balles entendues depuis moins de PHONE_GAME_PEER_MS. Retourne leur nombre ; s'il y en a au moins 4, ids[0..3] = les 4 au signal le plus fort, triées par identifiant.
int gamePickPeers(uint32_t now, uint16_t *ids) {
  int idx[PEERS]; int n = 0;
  for (int i = 0; i < PEERS; i++)
    if (peers[i].valid && (uint32_t)(now - peers[i].lastRx) < (uint32_t)PHONE_GAME_PEER_MS) idx[n++] = i;
  if (n < 4) { for (int k = 0; k < n; k++) ids[k] = peers[idx[k]].id; return n; }
  for (int a = 0; a < n - 1; a++) for (int b = a + 1; b < n; b++)
    if (peers[idx[b]].rssi > peers[idx[a]].rssi) { int t = idx[a]; idx[a] = idx[b]; idx[b] = t; }
  for (int k = 0; k < 4; k++) ids[k] = peers[idx[k]].id;
  for (int i = 0; i < 3; i++) for (int j = i + 1; j < 4; j++) if (ids[j] < ids[i]) { uint16_t t = ids[i]; ids[i] = ids[j]; ids[j] = t; }
  return n;
}

void gameBeginLocal(int8_t role, uint32_t t0, uint8_t gid, const uint16_t *roles) {
  uint32_t now = millis();
  gameOn = true; gRole = role; gGameId = gid;
  for (int i = 0; i < GAME_ROLES; i++) { gRoles[i] = roles[i]; memset(&gPeer[i], 0, sizeof(GamePeer)); }
  gT0 = t0; gLastElapsed = 0xFFFF; gLeaderRx = now; gAdvMs = now;
  gEvt = 0; gValid = 0; gEvtMs = 0; gPrevEvtMs = 0; gWinner = 0; gAbort = false; gJoinChecked = false; gAbortAt = 0;
  gArmed = false; gRearm = true; gAv = 0; gDc = 0; gLockUntil = 0; gPendEval = false; gFlashUntil = 0; gShownKey = 0xFFFFFFFFu;
  gestConsumed = true; gPending = false; gMatched = false;     // les boutons enfoncés pour lancer le jeu ne font rien d'autre
  syncSleepCmd = false;
  syncBurst = true; syncBurstIv = GAME_ADV_MS; syncBurstEnd = now + 120000UL;   // annonces toutes les 20 ms pendant toute la partie
  syncAdvertise();
  syncLog(L_GAME, gid, (uint16_t)role);
}

void gameEnd() {
  uint32_t now = millis();
  syncLog(L_GAMEEND, gameScore(0), gameScore(1));
#if DEBUG_SERIAL
  if (Serial) {                                       // réglage du détecteur : compare avec ce que tu as réellement fait
    Serial.print("JEU fini : role "); Serial.print((int)gRole); Serial.print(", mouvements detectes "); Serial.print((int)gEvt);
    Serial.print(", valides "); Serial.print((int)gValid); Serial.print(" | score A "); Serial.print((int)gameScore(0));
    Serial.print(" B "); Serial.println((int)gameScore(1));
  }
#endif
  gameOn = false; gRole = -1; gLastGameId = gGameId; gEndedMs = now; gTrigNextOk = now + 4000;
  syncBurst = false; syncSleepCmd = false;
  syncAdvertise();                                    // retour aux annonces normales (réglage de jonglage inchangé)
  uint8_t p = palIdx;
  setAnimation(animPos);                              // l'animation de jonglage repart proprement...
  palIdx = p;                                         // ...avec la même gamme
  solidInit = false; needShow = true;
}

// Le maître (balle sans bouton enfoncé) lance une partie : rôles = 4 balles enfoncées (2 équipes) + lui-même
void gameStartAsLeader(uint32_t now) {
  uint16_t ids[4]; int n = 0;
  for (int i = 0; i < PEERS && n < 4; i++)
    if (peers[i].valid && peers[i].down && (uint32_t)(now - peers[i].lastRx) < (uint32_t)GAME_DOWN_STALE_MS) ids[n++] = peers[i].id;
  if (n != 4) return;
  for (int i = 0; i < 3; i++) for (int j = i + 1; j < 4; j++) if (ids[j] < ids[i]) { uint16_t t = ids[i]; ids[i] = ids[j]; ids[j] = t; }
  uint16_t roles[GAME_ROLES] = {ids[0], ids[1], ids[2], ids[3], syncMyId};
  uint8_t gid = (uint8_t)(gLastGameId + 1 + (now & 3));
  gameBeginLocal(GR_W, now, gid, roles);
}

// Lancement depuis le téléphone : cette balle = témoin, les 4 autres balles entendues = joueurs (aucun bouton nécessaire)
bool gameStartFromPhone(uint32_t now, int *nFound) {
  uint16_t ids[PEERS]; int n = gamePickPeers(now, ids);
  *nFound = n;
  if (n < 4) return false;
  uint16_t roles[GAME_ROLES] = {ids[0], ids[1], ids[2], ids[3], syncMyId};
  uint8_t gid = (uint8_t)(gLastGameId + 1 + (now & 3));
  gameBeginLocal(GR_W, now, gid, roles);
  return true;
}

// Annonce de jeu reçue d'une autre balle
void gameHandle(const struct RxPkt &pk) {
  const uint8_t *d = pk.d;
  uint16_t id = (uint16_t)(d[5] | (d[6] << 8));
  uint8_t gid = d[7];
  uint16_t el = (uint16_t)(d[8] | (d[9] << 8));
  uint8_t fl = d[10];
  if (id == syncMyId) return;
  if (gameOn && gameKind != 0) return;                // une manche de réflexe est en cours : pas de jeu 6-7
  bool leaderPkt = (fl & 1) != 0;
  if (!gameOn) {
    if (!leaderPkt) return;
    if (gid == gLastGameId && (uint32_t)(pk.ms - gEndedMs) < 6000) return;   // reste d'une partie terminée
    uint16_t roles[GAME_ROLES];
    for (int i = 0; i < GAME_ROLES; i++) roles[i] = (uint16_t)(d[11 + 2 * i] | (d[12 + 2 * i] << 8));
    int8_t me = -1;
    for (int i = 0; i < GAME_ROLES; i++) if (roles[i] == syncMyId) me = (int8_t)i;
    if (me < 0 || me == GR_W) return;                 // cette balle ne joue pas
    if (roles[GR_W] != id) return;
    gameBeginLocal(me, pk.ms - el - (uint32_t)GAME_LAT_MS, gid, roles);
    return;
  }
  if (gid != gGameId) return;
  if (leaderPkt && (fl & 16)) { gameEnd(); return; }  // V42 : le maître annule la partie (tous les joueurs n'ont pas répondu)
  if (fl & 8) {                                       // ordre de veille générale
    if ((uint32_t)(millis() - syncBootMs) > (uint32_t)SYNC_SLEEP_IGNORE_MS) { syncSleepCmd = true; goToSleep(); }
    return;
  }
  if (leaderPkt) {
    if (id != gRoles[GR_W]) return;
    gLeaderRx = pk.ms;
    if (el != gLastElapsed) {                         // annonce neuve (et non une répétition de l'ancienne) : on recale l'horloge
      gLastElapsed = el;
      int32_t est = (int32_t)(pk.ms - el - (uint32_t)GAME_LAT_MS);
      int32_t diff = est - (int32_t)gT0;
      if (diff > 60 || diff < -60) gT0 = (uint32_t)est; else gT0 = (uint32_t)((int32_t)gT0 + diff / 3);
    }
    if (gRole != GR_W && ((fl >> 1) & 3)) gWinner = (fl >> 1) & 3;
    return;
  }
  int8_t r = gameRoleOf(id);
  if (r < 0 || r == gRole || r == GR_W) return;
  GamePeer &gp = gPeer[r];
  if (!gp.seen) { gp.seen = true; gp.evt = d[21]; }
  if (d[21] != gp.evt) {                              // la balle partenaire (ou adverse) vient de détecter un mouvement
    gp.evt = d[21];
    gp.evtPrevMs = gp.evtMs;
    gp.evtMs = pk.ms - (uint32_t)GAME_LAT_MS - (uint32_t)d[23];
  }
  gp.valid = d[22];
  gp.rx = pk.ms;
}

// Mouvement de la main : pic d'accélération verticale vers le haut (point bas du balancement)
void gameMotion(float dt, uint32_t now, bool active) {
  float av = dot3(gAb, up) - 1.0f;                    // accélération verticale en g (la pesanteur est retirée), + = vers le haut
  float k = dt / (dt + 1.0f / (6.2831853f * GAME_LP_HZ));
  gAv += k * (av - gAv);
  gDc += (gAv - gDc) * (dt / GAME_DC_S);               // moyenne lente : retire l'erreur de verticale (quelques degrés = quelques centièmes de g)
  float x = gAv - gDc;                                  // accélération verticale sans composante continue
  if (!gRearm && x < GAME_TH_HI * 0.4f) gRearm = true;   // après un mouvement, l'accélération doit retomber avant le suivant
  if (!active) gArmed = false;
  else if ((int32_t)(now - gLockUntil) >= 0 && gRearm) {
    if (!gArmed) {
      if (x > GAME_TH_HI) { gArmed = true; gPeak = x; gPeakT = now; }
    } else {
      if (x > gPeak) { gPeak = x; gPeakT = now; }
      if (x < gPeak * GAME_DROP || (uint32_t)(now - gPeakT) > 300) {         // le pic est passé : mouvement détecté
        gArmed = false; gRearm = false;
        gLockUntil = gPeakT + (uint32_t)GAME_MIN_GAP_MS;
        gEvt = (uint8_t)(gEvt + 1);
        gPrevEvtMs = gEvtMs; gEvtMs = gPeakT;
        gPendEval = true; gPendEvalAt = now + (uint32_t)GAME_VALID_DELAY_MS;
        syncAdvertise();                              // le compteur est annoncé tout de suite à l'autre balle du joueur
      }
    }
  }
  if (gPendEval && (int32_t)(now - gPendEvalAt) >= 0) {   // validation (un peu après, pour laisser arriver l'annonce du partenaire)
    gPendEval = false;
    int8_t pr = (int8_t)(gRole ^ 1);
    GamePeer &pp = gPeer[pr];
    bool ok = false;
    if (pp.seen && pp.evtMs) {
      uint32_t te = gEvtMs;
      uint32_t tp = ((int32_t)(pp.evtMs - te) <= 0) ? pp.evtMs : pp.evtPrevMs;   // dernier mouvement du partenaire AVANT le mien
      if (tp && (int32_t)(te - tp) >= 0 && (gPrevEvtMs == 0 || (int32_t)(tp - gPrevEvtMs) > 0)) {   // il a bougé depuis mon mouvement précédent
        float gap = (float)(te - tp);
        float per = gPrevEvtMs ? (float)(te - gPrevEvtMs) : 2.0f * gap;          // ma période (sinon : demi-période supposée)
        ok = gap >= (float)GAME_ALT_MIN_MS && gap <= per * GAME_ALT_HI && gap >= per * GAME_ALT_LO && gap <= (float)GAME_ALT_MAX_MS;
      }
    }
    if (ok) {
      gValid = (uint8_t)(gValid + 1);
      gFlashUntil = now + (uint32_t)GAME_FLASH_MS;
      syncAdvertise();
    }
  }
}

// V45 : égalité du 6-7 : la balle témoin affiche les 2 couleurs d'équipe séparées par une surface de liquide qui ondule (comme l'effet Liquide)
void gameLiquid2(const uint8_t *c1, const uint8_t *c2, uint32_t now) {
  static uint32_t lastMs = 0;
  float dt = lastMs ? (float)(uint32_t)(now - lastMs) * 0.001f : 0.01f;
  lastMs = now;
  if (dt > 0.05f) dt = 0.05f;
  if (dt > 0) sloshStep(dt);
  setStripLevel(GAME_LEVEL_FLASH);
  float amp = SLOSH_RIPPLE * slE;
  float ph1 = 2.0f * 3.14159265f * 2.3f * slT, ph2 = -2.0f * 3.14159265f * 3.4f * slT;
  for (int i = 0; i < NUM_LEDS; i++) {
    float sd = dot3(ledDir[i], sn);
    if (amp > 0.002f)
      sd += amp * (0.6f * sinf(ph1 + 5.0f * ledDir[i][0] + 3.0f * ledDir[i][1]) + 0.4f * sinf(ph2 + 4.0f * ledDir[i][2] - 5.0f * ledDir[i][1]));
    float x = sd / BLEND_WIDTH * 0.5f + 0.5f;
    if (x < 0) x = 0;
    if (x > 1) x = 1;
    float m = x * x * (3.0f - 2.0f * x);
    float k = ledGain[i];
    strip.setPixelColor(i, (uint8_t)((c1[0] + (c2[0] - c1[0]) * m) * k + 0.5f), (uint8_t)((c1[1] + (c2[1] - c1[1]) * m) * k + 0.5f), (uint8_t)((c1[2] + (c2[2] - c1[2]) * m) * k + 0.5f));
  }
  stripShow();
  gShownKey = 0xFFFFFFFFu;                            // le cache de gameShow ne correspond plus à l'affichage
}

void gameRender(int32_t tg, uint32_t now) {
  const int32_t T_LOB = GAME_LOBBY_MS, T_CNT = T_LOB + GAME_COUNT_MS, T_PLAY = T_CNT + GAME_PLAY_MS, T_WAIT = T_PLAY + GAME_RESULT_DELAY_MS;
  uint8_t c[3];
  gameRoleCol(gRole, c);
  if (tg < T_LOB) {                                   // couleurs des équipes : 2 balles bleues, 2 balles roses, 1 balle jaune (la témoin)
    gameShow(c[0], c[1], c[2], GAME_LEVEL_LOBBY);
  } else if (tg < T_CNT) {                            // compte à rebours : 3 clignotements, puis 2, puis 1
    int32_t tc = tg - T_LOB;
    int32_t n = 3 - tc / 1000, ms = tc % 1000;
    bool on = (n > 0) && (ms < n * 200) && ((ms % 200) < 100);
    if (on) gameShow(c[0], c[1], c[2], GAME_LEVEL_FLASH); else gameShow(0, 0, 0, GAME_LEVEL_BASE);
  } else if (tg < T_PLAY) {                           // le jeu
    int32_t tp = tg - T_CNT;
    if (gRole == GR_W) {                              // balle témoin : un tic par seconde
      if (tp % 1000 < GAME_TICK_MS) gameShow(c[0], c[1], c[2], GAME_LEVEL_FLASH); else gameShow(0, 0, 0, GAME_LEVEL_BASE);
    } else if (tp < 250 || (int32_t)(gFlashUntil - now) > 0) {     // "top" de départ, puis flash à chaque mouvement validé
      gameShow(c[0], c[1], c[2], GAME_LEVEL_FLASH);
    } else gameShow(c[0], c[1], c[2], GAME_LEVEL_BASE);
  } else if (tg < T_WAIT) {                           // le temps de recevoir les derniers compteurs
    if (gRole == GR_W) gameShow(0, 0, 0, GAME_LEVEL_BASE); else gameShow(c[0], c[1], c[2], GAME_LEVEL_BASE);
  } else {                                            // résultat
    uint8_t w = gWinner ? gWinner : 3;
    if (gRole == GR_W) {
      if (w == 3) gameLiquid2(GAME_COL[0], GAME_COL[1], now);       // V45 : égalité = les deux couleurs d'équipe, façon « liquide »
      else { const uint8_t *s = GAME_COL[w - 1]; gameShow(s[0], s[1], s[2], GAME_LEVEL_FLASH); }
    } else {
      uint8_t team = (gRole < 2) ? 1 : 2;
      if (w == 3) gameShow(c[0], c[1], c[2], GAME_LEVEL_BASE);
      else if (w == team) gameShow(c[0], c[1], c[2], GAME_LEVEL_FLASH);
      else gameShow(0, 0, 0, GAME_LEVEL_BASE);
    }
  }
}

// Appelée à chaque calcul (250 Hz) à la place de renderJuggling() pendant une partie
void gameStep(float dt, uint32_t now) {
  const int32_t T_CNT = GAME_LOBBY_MS + GAME_COUNT_MS, T_PLAY = T_CNT + GAME_PLAY_MS, T_WAIT = T_PLAY + GAME_RESULT_DELAY_MS, T_END = T_WAIT + GAME_RESULT_MS;
  int32_t tg = (int32_t)(now - gT0);
  if (tg < 0) tg = 0;
  if (tg >= T_END || (gRole != GR_W && (uint32_t)(now - gLeaderRx) > 3000)) { gameEnd(); return; }   // fin (ou maître perdu)
  if (gRole == GR_W && !gAbort && !gJoinChecked && tg >= (int32_t)GAME_LOBBY_MS - 200) {   // V42 : les 4 joueurs ont-ils répondu ?
    gJoinChecked = true;
    int nj = 0;
    for (int r = 0; r < 4; r++) if (gPeer[r].seen) nj++;
    if (nj < 4) {
      gAbort = true; gAbortAt = now + 600; phJoinFailMs = now | 1u; phJoinFailN = (uint8_t)nj;
      syncLog(L_GAMEEND, 0xFFFF, (uint16_t)nj);
      syncAdvertise();                                // l'annonce porte le drapeau « annulé » : les balles qui avaient rejoint s'arrêtent
    }
  }
  if (gAbort) {
    if (gRole == GR_W && (int32_t)(now - gAbortAt) >= 0) { gameEnd(); return; }
    gameShow(255, 0, 0, GAME_LEVEL_FLASH);            // (maître : rouge fixe 0,6 s)
    return;
  }
  if (gRole == GR_W) {
    if ((uint32_t)(now - gAdvMs) >= 200) { gAdvMs = now; syncAdvertise(); }   // horloge rafraîchie 5 fois par seconde
    if (gWinner == 0 && tg >= T_WAIT) { gWinner = gameWinner(); syncAdvertise(); }
  } else if (gWinner == 0 && tg >= T_WAIT + 800) gWinner = gameWinner();
  if (gRole >= 0 && gRole < GR_W) gameMotion(dt, now, tg >= T_CNT && tg < T_PLAY);   // (la validation d'un dernier mouvement se termine après la fin du jeu)
  gameRender(tg, now);
}
// ============================ MODE RÉFLEXE ============================
#if REFLEX_ACTIVE

// ---- MODE RÉFLEXE : qui attrape sa balle le plus vite quand elle flashe en rouge ----
//  Lancement : les 5 boutons enfoncés en même temps. La balle d'identifiant le plus grand devient le "maître" (elle donne
//  les rôles et l'horloge commune) ; chaque balle prend alors une couleur différente (REFLEX_COLORS), qu'elle garde.
//  Les 5 balles se calent sur l'horloge du maître : elles gardent le MINIMUM de (heure de réception - heure d'émission),
//  c'est-à-dire l'annonce qui a eu le moins de retard, ce qui élimine presque tout le jitter du Bluetooth.
//  Chacun pose sa balle. Quand les 5 balles sont immobiles depuis 1 s, le maître tire un délai de 1 à 5 s et annonce
//  l'INSTANT du flash (sur l'horloge commune) : les 5 balles flashent en rouge à cet instant précis, pas "quand le message arrive".
//  Un mouvement avant le flash = faux départ : la balle est éliminée de la manche. Après le flash, chaque balle mesure l'instant
//  où on la prend (sa vitesse de réaction, en ms) et l'annonce ; le plus rapide gagne. Les 5 balles prennent alors la couleur
//  du gagnant pendant 2 s, puis reviennent au jonglage.
enum { RP_LOBBY = 0, RP_WAIT = 1, RP_FLASH = 2, RP_RESULT = 3, RP_ABORT = 4 };
const uint8_t REFLEX_COL[5][3] = REFLEX_COLORS;
struct RStat { uint32_t rx; uint8_t fl; uint16_t rt; };      // ce que dit chaque autre balle : drapeaux (2 immobile, 4 a attrapé, 16 faux départ), temps de réaction
uint16_t rRoles[5];
int8_t rRole = -1;                                    // 0..4 ; 4 = le maître (identifiant le plus grand)
uint8_t rPhase = RP_LOBBY, rWinner = 0;               // rWinner : 0 personne, sinon (rôle + 1)
uint16_t rTFlash = 0, rRt = 0xFFFF;                   // instant du flash (ms, horloge commune) ; mon temps de réaction (ms)
uint32_t rT0 = 0, rLeaderRx = 0, rAdvMs = 0, rPhaseMs = 0, rResultMs = 0, rResolveAt = 0, rRelaxMs = 0, rStillSince = 0, rMoveSince = 0;
int32_t rMoveTg = 0;
bool rStill = false, rFalse = false, rCaught = false, rRefFrozen = false, rJoinOk = false;
uint8_t rLastFl = 0xFF;
float rRef[3] = {0, 1, 0};
RStat rst[5];
uint16_t rBestEl = 0;                                // follower : l'annonce du maître qui a eu le moins de retard (elle fixe l'horloge)...
uint32_t rBestRx = 0;
bool rBestOk = false;
int16_t rRtt[5];                                      // maître : aller-retour minimal avec chaque balle (ms) = 2 x le retard minimal de la radio
int32_t rBias = REFLEX_LMIN_MS;                       // maître : retard minimal de la radio (mesuré) ; il flashe avec ce retard pour tomber en même temps que les autres
uint32_t rRng = 12345;

static uint32_t rRand(uint32_t n) {                   // petit générateur (xorshift), graine = horloge fine + identifiant
  if (rRng == 12345) rRng = micros() ^ ((uint32_t)syncMyId << 16) ^ 0x9E3779B9u;
  rRng ^= rRng << 13; rRng ^= rRng >> 17; rRng ^= rRng << 5;
  return rRng % n;
}

uint8_t reflexFillPacket(uint8_t *d) {
  bool leader = (rRole == 4);
  uint32_t now = millis();
  uint16_t el = leader ? (uint16_t)(now - rT0) : 0xFFFF;
  memset(d, 0, GAME_LEN);
  d[0] = 0xFF; d[1] = 0xFF; d[2] = 'J'; d[3] = 'R'; d[4] = syncGroup;
  d[5] = (uint8_t)(syncMyId & 0xFF); d[6] = (uint8_t)(syncMyId >> 8);
  d[7] = gGameId;
  d[8] = (uint8_t)(el & 0xFF); d[9] = (uint8_t)(el >> 8);
  d[10] = (uint8_t)((leader ? 1 : 0) | (rStill ? 2 : 0) | (rCaught ? 4 : 0) | (rFalse ? 16 : 0));
  if (leader) {
    for (int i = 0; i < 5; i++) { d[11 + 2 * i] = (uint8_t)(rRoles[i] & 0xFF); d[12 + 2 * i] = (uint8_t)(rRoles[i] >> 8); }
    d[21] = (uint8_t)(rPhase | (rWinner << 3));
    d[22] = (uint8_t)(rTFlash & 0xFF); d[23] = (uint8_t)(rTFlash >> 8);
  } else {
    d[11] = (uint8_t)(rRt & 0xFF); d[12] = (uint8_t)(rRt >> 8);
    d[13] = (uint8_t)(now / 50);                      // change toutes les 50 ms : la balle n'est pas prise pour une répétition (filtre de doublons)
    d[14] = (uint8_t)(rBestEl & 0xFF); d[15] = (uint8_t)(rBestEl >> 8);   // écho de la meilleure annonce du maître et son âge : le maître en tire l'aller-retour
    uint32_t hold = (uint32_t)(now - rBestRx);
    d[16] = (uint8_t)(rBestOk && hold < 255 ? hold : 255);
  }
  return GAME_LEN;
}

void reflexBeginLocal(int8_t role, uint32_t t0, uint8_t gid, const uint16_t *roles) {
  uint32_t now = millis();
  gameOn = true; gameKind = 1; gRole = -1; gGameId = gid; rRole = role;
  for (int i = 0; i < 5; i++) { rRoles[i] = roles[i]; rst[i].rx = 0; rst[i].fl = 0; rst[i].rt = 0xFFFF; }
  rT0 = t0; rPhase = RP_LOBBY; rWinner = 0; rTFlash = 0; rLeaderRx = now; rAdvMs = now; rPhaseMs = now; rResultMs = 0; rResolveAt = 0; rRelaxMs = now;
  rRefFrozen = false; rStillSince = 0; rStill = false; rFalse = false; rCaught = false; rRt = 0xFFFF; rMoveSince = 0; rLastFl = 0xFF;
  rBestOk = false; rBestEl = 0; rBestRx = now; rBias = REFLEX_LMIN_MS; rJoinOk = false;
  for (int i = 0; i < 5; i++) rRtt[i] = 0x7FFF;
  for (int i = 0; i < 3; i++) rRef[i] = gAb[i];
  gShownKey = 0xFFFFFFFFu;
  gestConsumed = true; gPending = false; gMatched = false; syncSleepCmd = false;     // les boutons enfoncés pour lancer le jeu ne font rien d'autre
  syncBurst = true; syncBurstIv = GAME_ADV_MS; syncBurstEnd = now + 120000UL;
  syncAdvertise();
  syncLog(L_GAME, gid, (uint16_t)(100 + role));
}

void reflexEnd() {
  uint32_t now = millis();
  syncLog(L_GAMEEND, rWinner, rPhase);
  gameOn = false; gameKind = 0; reflexFast = false; gRole = -1; rRole = -1; gLastGameId = gGameId; gEndedMs = now; gTrigNextOk = now + 4000;
  syncBurst = false; syncSleepCmd = false;
  syncAdvertise();                                    // retour aux annonces normales (réglage de jonglage inchangé)
  uint8_t p = palIdx;
  setAnimation(animPos);
  palIdx = p;
  solidInit = false; needShow = true;
}

// 5 boutons enfoncés : la balle d'identifiant le plus grand est le maître
void reflexStartAsLeader(uint32_t now) {
  uint16_t ids[5]; int n = 0;
  for (int i = 0; i < PEERS && n < 4; i++)
    if (peers[i].valid && peers[i].down && (uint32_t)(now - peers[i].lastRx) < (uint32_t)GAME_DOWN_STALE_MS) ids[n++] = peers[i].id;
  if (n != 4) return;
  ids[4] = syncMyId;
  for (int i = 0; i < 4; i++) for (int j = i + 1; j < 5; j++) if (ids[j] < ids[i]) { uint16_t t = ids[i]; ids[i] = ids[j]; ids[j] = t; }
  if (ids[4] != syncMyId) return;                     // (un autre a un identifiant plus grand : c'est lui le maître)
  uint8_t gid = (uint8_t)(gLastGameId + 1 + (now & 3));
  reflexBeginLocal(4, now, gid, ids);
}

// Lancement depuis le téléphone : cette balle = maître (rôle 4), même si son identifiant n'est pas le plus grand
bool reflexStartFromPhone(uint32_t now, int *nFound) {
  uint16_t ids[PEERS]; int n = gamePickPeers(now, ids);
  *nFound = n;
  if (n < 4) return false;
  ids[4] = syncMyId;
  uint8_t gid = (uint8_t)(gLastGameId + 1 + (now & 3));
  reflexBeginLocal(4, now, gid, ids);
  return true;
}

void rClockSeen(uint32_t cand, uint16_t el, uint32_t rx) {   // horloge commune : on garde l'annonce qui a eu le MOINS de retard
  if ((int32_t)(cand - rT0) <= 0) { rT0 = cand; rBestEl = el; rBestRx = rx; rBestOk = true; }
}

// Annonce reçue d'une autre balle pendant (ou pour lancer) une manche
void reflexHandle(const struct RxPkt &pk) {
  const uint8_t *d = pk.d;
  uint16_t id = (uint16_t)(d[5] | (d[6] << 8));
  uint8_t gid = d[7];
  uint16_t el = (uint16_t)(d[8] | (d[9] << 8));
  uint8_t fl = d[10];
  if (id == syncMyId) return;
  if (gameOn && gameKind != 1) return;
  bool leaderPkt = (fl & 1) != 0;
  if (!gameOn) {
    if (!leaderPkt) return;
    if (gid == gLastGameId && (uint32_t)(pk.ms - gEndedMs) < 6000) return;   // reste d'une manche terminée
    uint16_t roles[5];
    for (int i = 0; i < 5; i++) roles[i] = (uint16_t)(d[11 + 2 * i] | (d[12 + 2 * i] << 8));
    int8_t me = -1;
    for (int i = 0; i < 5; i++) if (roles[i] == syncMyId) me = (int8_t)i;
    if (me < 0 || me == 4 || roles[4] != id) return;
    reflexBeginLocal(me, pk.ms - el, gid, roles);
    return;
  }
  if (gid != gGameId) return;
  if (leaderPkt) {
    if (id != rRoles[4]) return;
    rLeaderRx = pk.ms;
    rClockSeen(pk.ms - el, el, pk.ms);
    uint8_t ph = d[21] & 7, win = (d[21] >> 3) & 7;
    if (ph > rPhase && ph <= RP_ABORT) {
      rPhase = ph; rPhaseMs = pk.ms;
      if (ph == RP_RESULT && !rResultMs) rResultMs = pk.ms;
    }
    if (ph == RP_WAIT || ph == RP_FLASH) rTFlash = (uint16_t)(d[22] | (d[23] << 8));
    if (win && win <= 5) rWinner = win;
    return;
  }
  int r = -1;
  for (int i = 0; i < 5; i++) if (rRoles[i] == id) r = i;
  if (r < 0 || r == rRole) return;
  rst[r].rx = pk.ms; rst[r].fl = fl; rst[r].rt = (uint16_t)(d[11] | (d[12] << 8));
  if (rRole == 4 && d[16] != 255) {                   // maître : aller-retour = (réception - âge de l'écho) - (émission de l'annonce renvoyée) ; le minimum vaut 2 x le retard minimal
    int32_t rtt = (int32_t)(pk.ms - (uint32_t)d[16] - rT0 - (uint32_t)(uint16_t)(d[14] | (d[15] << 8)));
    if (rtt >= 0 && rtt < 200 && rtt < rRtt[r]) rRtt[r] = (int16_t)rtt;
  }
}

// Mouvement de CETTE balle : immobile ? faux départ ? attrapée ?
void reflexMotion(float dt, uint32_t now, int32_t tg) {
  float dw = norm3(gWb);
  float dd[3] = {gAb[0] - rRef[0], gAb[1] - rRef[1], gAb[2] - rRef[2]};
  float da = norm3(dd);
  float am = norm3(gAb);
  if (!rRefFrozen) {
    bool calm = dw < REFLEX_STILL_GYRO && fabsf(am - 1.0f) < REFLEX_STILL_ACC && da < 2.0f * REFLEX_STILL_ACC;
    float k = calm ? dt / 0.3f : 1.0f;                // la référence suit la balle quand elle est calme, la rattrape tout de suite sinon
    if (k > 1.0f) k = 1.0f;
    for (int i = 0; i < 3; i++) rRef[i] += (gAb[i] - rRef[i]) * k;
    if (calm) {
      if (!rStillSince) rStillSince = now | 1u;
      rStill = (uint32_t)(now - rStillSince) >= (uint32_t)REFLEX_STILL_MS;
    } else { rStillSince = 0; rStill = false; }
    return;
  }
  if (rFalse || rCaught) return;
  bool flashing = tg >= (int32_t)rTFlash && rPhase >= RP_FLASH;
  bool moved = flashing ? (da > REFLEX_CATCH_ACC || dw > REFLEX_CATCH_GYRO) : (da > REFLEX_FALSE_ACC || dw > REFLEX_FALSE_GYRO);
  if (!moved) { rMoveSince = 0; return; }
  if (!rMoveSince) { rMoveSince = now | 1u; rMoveTg = tg; return; }   // il faut 2 mesures de suite (pas un parasite)
  if (flashing) {
    int32_t rt = rMoveTg - (int32_t)rTFlash;          // instant du premier dépassement du seuil (pas celui de la confirmation)
    if (rt < 0) rt = 0;
    if (rt > 0xFFFE) rt = 0xFFFE;
    rRt = (uint16_t)rt; rCaught = true;
  } else rFalse = true;
}

void reflexResolve(uint32_t now) {                    // maître : le temps de réaction le plus court gagne
  int best = -1; uint16_t bt = 0xFFFF;
  for (int r = 0; r < 5; r++) {
    bool ca, fs; uint16_t rt;
    if (r == 4) { ca = rCaught; fs = rFalse; rt = rRt; }
    else { ca = (rst[r].fl & 4) != 0; fs = (rst[r].fl & 16) != 0; rt = rst[r].rt; }
    if (ca && !fs && rt != 0xFFFF && (best < 0 || rt < bt)) { best = r; bt = rt; }
  }
  rWinner = (uint8_t)(best < 0 ? 0 : best + 1);
  rPhase = best < 0 ? RP_ABORT : RP_RESULT;
  rResultMs = rPhaseMs = now;
  syncLog(L_GAMEEND, rWinner, bt);
  syncAdvertise();
}

void reflexRender(int32_t tg) {
  uint8_t c[3];
  int rr = rRole < 0 ? 0 : rRole;
  c[0] = REFLEX_COL[rr][0]; c[1] = REFLEX_COL[rr][1]; c[2] = REFLEX_COL[rr][2];
  if (rPhase == RP_LOBBY) {                           // V45 : chaque balle de SA couleur, bien visible : chacun repère la sienne
    if (rFalse) gameShow(0, 0, 0, REFLEX_LEVEL_BASE); else gameShow(c[0], c[1], c[2], REFLEX_ID_LEVEL);
    return;
  }
  if (rPhase == RP_WAIT && !rFalse) {                 // V45 : 3 flashs rouges rapides, puis la couleur de la balle jusqu'au vrai flash
    uint32_t te = (uint32_t)(millis() - rPhaseMs);
    if (te < (uint32_t)(REFLEX_PRE_FLASHES * 2 * REFLEX_PRE_FLASH_MS)) {
      if ((te % (2 * REFLEX_PRE_FLASH_MS)) < REFLEX_PRE_FLASH_MS) gameShow(255, 0, 0, REFLEX_LEVEL_FLASH); else gameShow(0, 0, 0, REFLEX_LEVEL_FLASH);
      return;
    }
  }
  if (rPhase == RP_RESULT) {                          // couleur du gagnant, partout
    if (rWinner >= 1 && rWinner <= 5) gameShow(REFLEX_COL[rWinner - 1][0], REFLEX_COL[rWinner - 1][1], REFLEX_COL[rWinner - 1][2], REFLEX_LEVEL_FLASH);
    return;
  }
  if (rPhase == RP_FLASH) {
    if (rFalse) { gameShow(0, 0, 0, REFLEX_LEVEL_BASE); return; }
    if (rCaught) { gameShow(c[0], c[1], c[2], REFLEX_LEVEL_BASE); return; }
    int32_t tf = tg - (int32_t)rTFlash;
    if (tf < 0) tf = 0;
    if ((tf % (2 * REFLEX_BLINK_MS)) < REFLEX_BLINK_MS) gameShow(255, 0, 0, REFLEX_LEVEL_FLASH); else gameShow(0, 0, 0, REFLEX_LEVEL_FLASH);
    return;
  }
  if (rFalse) gameShow(0, 0, 0, REFLEX_LEVEL_BASE);   // faux départ : la balle s'éteint
  else gameShow(c[0], c[1], c[2], REFLEX_LEVEL_BASE); // couleur gardée tout le long
}

// Appelée à chaque calcul à la place de renderJuggling() pendant une manche
void reflexStep(float dt, uint32_t now) {
  bool leader = (rRole == 4);
  if (leader && rPhase == RP_LOBBY) {                 // retard minimal de la radio = la moitié du plus petit aller-retour, moyennée sur les balles qui répondent
    int32_t sum = 0, n = 0;
    for (int r = 0; r < 4; r++) if (rRtt[r] != 0x7FFF) { sum += rRtt[r]; n++; }
    if (n) rBias = (sum + n) / (2 * n);               // (arrondi)
  }
  int32_t tg = (int32_t)(now - rT0) - (leader ? rBias : 0);
  if (tg > 60000 || (!leader && (uint32_t)(now - rLeaderRx) > 3000)) { reflexEnd(); return; }
  if (!leader && (uint32_t)(now - rRelaxMs) >= 2500) { rRelaxMs = now; rT0 += 1; }     // laisse l'estimation d'horloge remonter un peu (dérive des quartz)
  if (rPhase == RP_WAIT && tg >= (int32_t)rTFlash) rPhase = RP_FLASH;
  if (rPhase >= RP_WAIT && !rRefFrozen) rRefFrozen = true;                              // l'immobilité est constatée : la référence ne bouge plus
  reflexMotion(dt, now, tg);

  if (leader) {
    if (rPhase == RP_LOBBY) {
      bool all = rStill;
      int nj = 0;
      for (int r = 0; r < 4; r++) {
        bool here = rst[r].rx && (uint32_t)(now - rst[r].rx) < 600;
        if (here) nj++;
        if (!(here && (rst[r].fl & 2))) all = false;
      }
      if (nj == 4 && !rJoinOk) {                      // V42 : les 4 autres balles ont répondu : le téléphone est déconnecté (radio libre)
        rJoinOk = true;
#if PHONE_ACTIVE
        if (phoneConn && !phKick) { phKick = true; phKickAt = now + 300; }
#endif
      }
      if (!rJoinOk && tg > (int32_t)GAME_JOIN_MS) { phJoinFailMs = now | 1u; phJoinFailN = (uint8_t)nj; syncLog(L_GAMEEND, 0xFFFF, (uint16_t)nj); rPhase = RP_ABORT; rPhaseMs = now; syncAdvertise(); }
      else if (tg > (int32_t)REFLEX_LOBBY_MAX_MS) { rPhase = RP_ABORT; rPhaseMs = now; syncAdvertise(); }
      else if (all && tg >= (int32_t)REFLEX_ID_MS) {                                 // V45 : les couleurs sont affichées depuis 3,5 s et les 5 balles sont immobiles depuis 1 s : 3 flashs, puis le délai aléatoire
        uint32_t dly = REFLEX_WAIT_MIN_MS + rRand(REFLEX_WAIT_MAX_MS - REFLEX_WAIT_MIN_MS + 1);
        rTFlash = (uint16_t)(tg + (int32_t)REFLEX_PRE_MS + (int32_t)dly);
        rPhase = RP_WAIT; rPhaseMs = now; rRefFrozen = true;
        syncLog(L_GAME, rTFlash, (uint16_t)dly);
        syncAdvertise();
      }
    } else if (rPhase == RP_FLASH) {
      int known = 0, eligible = 0, caught = 0;
      for (int r = 0; r < 5; r++) {
        bool ca = (r == 4) ? rCaught : ((rst[r].fl & 4) != 0), fs = (r == 4) ? rFalse : ((rst[r].fl & 16) != 0);
        if (!fs) eligible++;
        if (ca && !fs) caught++;
      }
      known = caught;
      if (known > 0 && !rResolveAt) rResolveAt = now + (uint32_t)REFLEX_RESOLVE_MS;
      if (known > 0 && (caught >= eligible || (int32_t)(now - rResolveAt) >= 0)) reflexResolve(now);
      else if (tg - (int32_t)rTFlash > (int32_t)REFLEX_CATCH_MAX_MS) { rPhase = RP_ABORT; rPhaseMs = now; syncAdvertise(); }
    }
    if ((uint32_t)(now - rAdvMs) >= (uint32_t)REFLEX_ADV_MS) { rAdvMs = now; syncAdvertise(); }   // l'horloge est rafraîchie très souvent : les récepteurs gardent la meilleure
  } else {
    uint8_t fl = (uint8_t)((rStill ? 2 : 0) | (rCaught ? 4 : 0) | (rFalse ? 16 : 0));
    if (fl != rLastFl || (uint32_t)(now - rAdvMs) >= 50) { rLastFl = fl; rAdvMs = now; syncAdvertise(); }
  }

  if (rPhase == RP_RESULT && rResultMs && (uint32_t)(now - rResultMs) >= (uint32_t)REFLEX_RESULT_MS + (leader ? 250u : 0u)) { reflexEnd(); return; }
  if (rPhase == RP_ABORT && (uint32_t)(now - rPhaseMs) >= (leader ? 700u : 400u)) { reflexEnd(); return; }
  reflexFast = (rPhase == RP_WAIT || rPhase == RP_FLASH);                                // pendant l'attente et le flash : calcul toutes les 1 ms (flash et détection précis à 1 ms)
  reflexRender(tg);
}
#else
uint8_t reflexFillPacket(uint8_t *d) { memset(d, 0, GAME_LEN); return GAME_LEN; }
void reflexHandle(const struct RxPkt &) {}
void reflexStep(float, uint32_t) {}
void reflexStartAsLeader(uint32_t) {}
#endif

// ============================ SIMON (V40) ============================
#if SIMON_ACTIVE
//  Jeu du Simon, 5 balles. Lancement : les 5 boutons enfoncés, les 5 balles TÊTE EN BAS (la balle d'identifiant le plus
//  grand est le maître), ou la commande M du téléphone (la balle connectée est le maître).
//  Déroulement : les balles sont éteintes (couleur très faible, juste pour voir qu'elles jouent) ; quand les 5 sont immobiles depuis 1 s :
//  manche 1 = une balle s'allume 1 s ; puis toutes éteintes, le joueur la touche (elle s'allume tant qu'il la tient). Manche n =
//  les n premières balles de la suite s'allument 1 s chacune, puis toutes éteintes et le joueur les touche dans l'ordre. La partie
//  s'arrête à la première erreur (ou après 10 s sans toucher) : la balle touchée à tort passe 0,6 s au rouge puis clignote en
//  blanc autant de fois que de manches réussies. Le maître tient toute la partie (suite, manche, étape) et l'annonce ; les autres
//  balles n'annoncent que "immobile / tenue" et un compteur de prises. Chaque balle affiche sa couleur dès qu'on la prend.
enum { SP_LOBBY = 0, SP_PAUSE = 1, SP_SHOW = 2, SP_INPUT = 3, SP_OVER = 4 };
const uint8_t SIMON_COL[5][3] = SIMON_COLORS;
struct SStat { uint32_t rx; uint8_t fl, ctr; };       // ce que dit chaque autre balle : drapeaux (2 immobile, 4 tenue), compteur de prises
uint16_t smRoles[5];
int8_t smRole = -1;                                   // 0..4 ; 4 = le maître
uint8_t smPhase = SP_LOBBY, smLit = 0xFF, smRound = 1, smProg = 0, smWrong = 0xFF;   // smLit : rôle allumé, 0xFF personne, 0xFD toutes (flash blanc)
uint8_t smSeq[SIMON_MAX];                             // suite (maître)
uint8_t smShowIdx = 0, smLastPick = 0xFF, smOwnCtr = 0;
bool smWaitRel = false, smFlash = false;
uint32_t smPhaseMs = 0, smLeaderRx = 0, smAdvMs = 0, smStepMs = 0, smInputMs = 0, smDeadUntil = 0, smOverMs = 0, smStartMs = 0, smSigLast = 0;
SStat smst[5];
bool smHeld = false, smStill = false, smArmed = false, smJoinOk = false;
uint8_t smTouchCtr = 0, smMov = 0;
uint32_t smMovSince = 0;                              // V45 : début du mouvement de soulèvement en cours (0 = aucun)
uint32_t smCalmSince = 0, smHeldMs = 0;
float smRef[3] = {0, 1, 0};
uint32_t smRng = 54321;

static uint32_t smRand(uint32_t n) {
  if (smRng == 54321) smRng = micros() ^ ((uint32_t)syncMyId << 12) ^ 0x7F4A7C15u;
  smRng ^= smRng << 13; smRng ^= smRng >> 17; smRng ^= smRng << 5;
  return smRng % n;
}

uint8_t simonFillPacket(uint8_t *d) {
  bool leader = (smRole == 4);
  uint32_t now = millis();
  memset(d, 0, GAME_LEN);
  d[0] = 0xFF; d[1] = 0xFF; d[2] = 'J'; d[3] = 'S'; d[4] = syncGroup;
  d[5] = (uint8_t)(syncMyId & 0xFF); d[6] = (uint8_t)(syncMyId >> 8);
  d[7] = gGameId;
  d[8] = (uint8_t)((leader ? 1 : 0) | (smStill ? 2 : 0) | (smHeld ? 4 : 0));
  if (leader) {
    uint8_t l5 = (smLit == 0xFF) ? 31 : (smLit == 0xFD) ? 30 : smLit;
    d[9] = (uint8_t)(smPhase | (l5 << 3));
    d[10] = (uint8_t)(now / 50);                      // change toutes les 50 ms : l'annonce n'est pas prise pour une répétition (filtre de doublons)
    for (int i = 0; i < 5; i++) { d[11 + 2 * i] = (uint8_t)(smRoles[i] & 0xFF); d[12 + 2 * i] = (uint8_t)(smRoles[i] >> 8); }
    d[21] = smRound; d[22] = smProg; d[23] = smWrong;
  } else {
    d[13] = (uint8_t)(now / 50);
    d[14] = smTouchCtr;
  }
  return GAME_LEN;
}

void simonBeginLocal(int8_t role, uint8_t gid, const uint16_t *roles) {
  uint32_t now = millis();
  gameOn = true; gameKind = 2; gRole = -1; gGameId = gid; smRole = role;
  for (int i = 0; i < 5; i++) { smRoles[i] = roles[i]; smst[i].rx = 0; smst[i].fl = 0; smst[i].ctr = 0; }
  smPhase = SP_LOBBY; smLit = 0xFF; smRound = 1; smProg = 0; smWrong = 0xFF; smShowIdx = 0; smLastPick = 0xFF;
  smLeaderRx = now; smAdvMs = now; smPhaseMs = now; smStartMs = now; smOverMs = 0; smInputMs = now; smDeadUntil = now; smStepMs = now;
  smWaitRel = false; smFlash = false;
  smHeld = false; smStill = false; smArmed = false; smTouchCtr = 0; smOwnCtr = 0; smMov = 0; smMovSince = 0; smCalmSince = 0; smHeldMs = 0; smJoinOk = false;
  for (int i = 0; i < 3; i++) smRef[i] = gAb[i];
  smSigLast = 0xFFFFFFFFu;
  if (role == 4) {                                    // la suite entière est tirée tout de suite ; deux balles de suite sont toujours différentes
    uint8_t prev = 0xFF;
    for (int i = 0; i < SIMON_MAX; i++) {
      uint8_t v = (uint8_t)smRand(5);
      if (v == prev) v = (uint8_t)((v + 1 + smRand(4)) % 5);
      smSeq[i] = v; prev = v;
    }
  }
  gShownKey = 0xFFFFFFFFu;
  gestConsumed = true; gPending = false; gMatched = false; syncSleepCmd = false;      // les boutons enfoncés pour lancer le jeu ne font rien d'autre
  syncBurst = true; syncBurstIv = GAME_ADV_MS; syncBurstEnd = now + 120000UL;
  syncAdvertise();
  syncLog(L_GAME, gid, (uint16_t)(200 + role));
}

void simonEnd() {
  uint32_t now = millis();
  syncLog(L_GAMEEND, smRound, smPhase);
  gameOn = false; gameKind = 0; gRole = -1; smRole = -1; gLastGameId = gGameId; gEndedMs = now; gTrigNextOk = now + 4000;
  syncBurst = false; syncSleepCmd = false;
  syncAdvertise();                                    // retour aux annonces normales (réglage de jonglage inchangé)
  uint8_t p = palIdx;
  setAnimation(animPos);
  palIdx = p;
  solidInit = false; needShow = true;
}

// 5 boutons enfoncés, têtes en bas : la balle d'identifiant le plus grand est le maître
void simonStartAsLeader(uint32_t now) {
  uint16_t ids[5]; int n = 0;
  for (int i = 0; i < PEERS && n < 4; i++)
    if (peers[i].valid && peers[i].down && (uint32_t)(now - peers[i].lastRx) < (uint32_t)GAME_DOWN_STALE_MS) ids[n++] = peers[i].id;
  if (n != 4) return;
  ids[4] = syncMyId;
  for (int i = 0; i < 4; i++) for (int j = i + 1; j < 5; j++) if (ids[j] < ids[i]) { uint16_t t = ids[i]; ids[i] = ids[j]; ids[j] = t; }
  if (ids[4] != syncMyId) return;
  uint8_t gid = (uint8_t)(gLastGameId + 1 + (now & 3));
  simonBeginLocal(4, gid, ids);
}

// Lancement depuis le téléphone : cette balle = maître (rôle 4)
bool simonStartFromPhone(uint32_t now, int *nFound) {
  uint16_t ids[PEERS]; int n = gamePickPeers(now, ids);
  *nFound = n;
  if (n < 4) return false;
  ids[4] = syncMyId;
  uint8_t gid = (uint8_t)(gLastGameId + 1 + (now & 3));
  simonBeginLocal(4, gid, ids);
  return true;
}

void simonOver(uint8_t wrong, uint32_t now) {         // maître : fin de partie
  smWrong = wrong; smPhase = SP_OVER; smOverMs = now; smPhaseMs = now; smLit = 0xFF;
  syncLog(L_GAMEEND, smRound, wrong);
}

void simonPick(int r, uint32_t now) {                 // maître : le joueur a pris la balle de rôle r
  if (smPhase != SP_INPUT || r == (int)smLastPick) return;
  if (smSeq[smProg] == r) {
    smLastPick = (uint8_t)r; smProg++; smInputMs = now;
    if (smProg >= smRound) {                          // suite complète : manche suivante (après avoir reposé toutes les balles)
      if (smRound >= SIMON_MAX) { simonOver((uint8_t)r, now); return; }
      smRound++; smProg = 0; smPhase = SP_PAUSE; smPhaseMs = now; smWaitRel = true; smFlash = true; smLit = 0xFF;
    }
  } else simonOver((uint8_t)r, now);
}

// Annonce reçue d'une autre balle
void simonHandle(const struct RxPkt &pk) {
  const uint8_t *d = pk.d;
  uint16_t id = (uint16_t)(d[5] | (d[6] << 8));
  uint8_t gid = d[7];
  uint8_t fl = d[8];
  if (id == syncMyId) return;
  if (gameOn && gameKind != 2) return;
  bool leaderPkt = (fl & 1) != 0;
  if (!gameOn) {
    if (!leaderPkt) return;
    if (gid == gLastGameId && (uint32_t)(pk.ms - gEndedMs) < 6000) return;   // reste d'une partie terminée
    uint16_t roles[5];
    for (int i = 0; i < 5; i++) roles[i] = (uint16_t)(d[11 + 2 * i] | (d[12 + 2 * i] << 8));
    int8_t me = -1;
    for (int i = 0; i < 5; i++) if (roles[i] == syncMyId) me = (int8_t)i;
    if (me < 0 || me == 4 || roles[4] != id) return;
    simonBeginLocal(me, gid, roles);
  }
  if (gid != gGameId) return;
  if (leaderPkt) {
    if (smRole == 4 || id != smRoles[4]) return;
    smLeaderRx = pk.ms;
    uint8_t ph = d[9] & 7, l5 = (uint8_t)(d[9] >> 3);
    if (ph <= SP_OVER) {
      if (ph != smPhase) { smPhase = ph; smPhaseMs = pk.ms; if (ph == SP_OVER) smOverMs = pk.ms; }
      smLit = (l5 == 31) ? 0xFF : (l5 == 30) ? 0xFD : l5;
    }
    smRound = d[21]; smProg = d[22]; smWrong = d[23];
    return;
  }
  if (smRole != 4) return;                            // (les autres balles ne s'intéressent qu'au maître)
  int r = -1;
  for (int i = 0; i < 5; i++) if (smRoles[i] == id) r = i;
  if (r < 0 || r == 4) return;
  uint8_t ctr = d[14];
  bool known = smst[r].rx != 0;
  bool pick = known && ctr != smst[r].ctr && smPhase == SP_INPUT && (int32_t)(pk.ms - smDeadUntil) >= 0;
  smst[r].rx = pk.ms; smst[r].fl = fl; smst[r].ctr = ctr;
  if (pick) simonPick(r, pk.ms);
}

// Mouvement de CETTE balle : immobile ? prise ? reposée ?
void simonMotion(float dt, uint32_t now) {
  float dw = norm3(gWb), am = norm3(gAb);
  float dd[3] = {gAb[0] - smRef[0], gAb[1] - smRef[1], gAb[2] - smRef[2]};
  float da = norm3(dd);
  bool calm = dw < REFLEX_STILL_GYRO && fabsf(am - 1.0f) < REFLEX_STILL_ACC && da < 2.0f * REFLEX_STILL_ACC;
  bool frozen = (!smHeld && smArmed);                 // balle posée et prête : la référence ne bouge plus quand elle bouge
  float tau = smHeld ? 0.1f : 0.3f;
  float k = calm ? dt / tau : (frozen ? 0.0f : 1.0f);
  if (k > 1.0f) k = 1.0f;
  for (int i = 0; i < 3; i++) smRef[i] += (gAb[i] - smRef[i]) * k;
  if (calm) { if (!smCalmSince) smCalmSince = now | 1u; } else smCalmSince = 0;
  uint32_t cs = smCalmSince ? (uint32_t)(now - smCalmSince) : 0;
  smStill = cs >= (uint32_t)SIMON_STILL_MS;
  if (!smHeld) {
    if (!smArmed) { if (cs >= (uint32_t)SIMON_ARM_MS) smArmed = true; smMov = 0; }
    else {
      bool moved = da > SIMON_LIFT_ACC || dw > SIMON_LIFT_GYRO;                      // V45 : seuils plus hauts : il faut vraiment soulever la balle
      if (moved) { if (!smMovSince) smMovSince = now | 1u; } else smMovSince = 0;
      if (smMovSince && (uint32_t)(now - smMovSince) >= (uint32_t)SIMON_LIFT_MS) {   // mouvement soutenu 80 ms : la balle est soulevée
        smHeld = true; smArmed = false; smMov = 0; smMovSince = 0; smHeldMs = now;
#if !SIMON_CHOICE_ON_PUT
        smTouchCtr++;
#endif
      }
    }
  } else if (cs >= (uint32_t)SIMON_REL_MS && (uint32_t)(now - smHeldMs) >= (uint32_t)SIMON_MINHELD_MS) {
    smHeld = false; smArmed = false; smMov = 0; smMovSince = 0;
#if SIMON_CHOICE_ON_PUT
    smTouchCtr++;                                     // V45 : la balle a été soulevée puis reposée : c'est le choix
#endif
    for (int i = 0; i < 3; i++) smRef[i] = gAb[i];
  }
}

void simonRender(uint32_t now) {
  int rr = smRole < 0 ? 0 : smRole;
  const uint8_t *c = SIMON_COL[rr];
  uint8_t lv = SIMON_LEVEL_LIT;
  switch (smPhase) {
    case SP_LOBBY: if (smStill) gameShow(0, 0, 0, SIMON_LEVEL_LOBBY); else gameShow(c[0], c[1], c[2], SIMON_LEVEL_LOBBY); break;   // V42 : immobile = éteinte
    case SP_PAUSE:
    case SP_SHOW:
      if (smPhase == SP_PAUSE && smHeld && smLit == 0xFF) gameShow(c[0], c[1], c[2], lv);   // dernière balle de la suite : allumée tant qu'on la tient
      else if (smLit == 0xFD) gameShow(255, 255, 255, lv);
      else if (smLit == (uint8_t)rr) gameShow(c[0], c[1], c[2], lv);
      else gameShow(0, 0, 0, lv);
      break;
    case SP_INPUT:
      if (smHeld) gameShow(c[0], c[1], c[2], lv); else gameShow(0, 0, 0, lv);
      break;
    default: {                                        // SP_OVER
      if (smWrong != (uint8_t)rr) { gameShow(0, 0, 0, lv); break; }
      uint32_t t = (uint32_t)(now - smOverMs);
      if (t < (uint32_t)SIMON_RED_MS) { gameShow(255, 0, 0, 255); break; }
      uint32_t t0 = (uint32_t)SIMON_RED_MS + (uint32_t)SIMON_DARK_MS;
      if (t < t0) { gameShow(0, 0, 0, lv); break; }
      uint32_t u = t - t0, i = u / (2u * SIMON_BLINK_MS);
      if (i < (uint32_t)(smRound - 1) && (u % (2u * SIMON_BLINK_MS)) < (uint32_t)SIMON_BLINK_MS) gameShow(255, 255, 255, lv); else gameShow(0, 0, 0, lv);
    }
  }
}

// Appelée à chaque calcul à la place de renderJuggling() pendant une partie de Simon
void simonStep(float dt, uint32_t now) {
  bool leader = (smRole == 4);
  simonMotion(dt, now);
  if (leader) {
    switch (smPhase) {
      case SP_LOBBY: {
        bool all = smStill;
        int nj = 0;
        for (int r = 0; r < 4; r++) {
          bool here = smst[r].rx && (uint32_t)(now - smst[r].rx) < 600;
          if (here) nj++;
          if (!(here && (smst[r].fl & 2))) all = false;
        }
        if (nj == 4) smJoinOk = true;
        if (!smJoinOk && (uint32_t)(now - smStartMs) > (uint32_t)GAME_JOIN_MS) { phJoinFailMs = now | 1u; phJoinFailN = (uint8_t)nj; simonOver(0xFF, now); }   // V42 : tous n'ont pas répondu : partie annulée
        else if ((uint32_t)(now - smStartMs) > (uint32_t)SIMON_LOBBY_MAX_MS) simonOver(0xFF, now);
        else if (all) { smPhase = SP_PAUSE; smPhaseMs = now; smFlash = false; smWaitRel = false; }
        break;
      }
      case SP_PAUSE: {
        if (smWaitRel) {                              // toutes les balles doivent être reposées
          bool any = smHeld;
          for (int r = 0; r < 4; r++) if ((smst[r].fl & 4) && (uint32_t)(now - smst[r].rx) < 600) any = true;
          if (!any) { smWaitRel = false; smPhaseMs = now; }
          break;
        }
        uint32_t t = (uint32_t)(now - smPhaseMs);
        smLit = (smFlash && t < (uint32_t)SIMON_FLASH_MS) ? 0xFD : 0xFF;
        if (t >= (uint32_t)SIMON_PAUSE_MS) { smPhase = SP_SHOW; smShowIdx = 0; smStepMs = now; smPhaseMs = now; smLit = smSeq[0]; }
        break;
      }
      case SP_SHOW: {
        uint32_t t = (uint32_t)(now - smStepMs);
        if (smLit != 0xFF) { if (t >= (uint32_t)SIMON_LIT_MS) { smLit = 0xFF; smStepMs = now; smShowIdx++; } }
        else if (t >= (uint32_t)SIMON_GAP_MS) {
          if (smShowIdx >= smRound) {                 // la suite est montrée : à toi
            smPhase = SP_INPUT; smPhaseMs = now; smInputMs = now; smDeadUntil = now + (uint32_t)SIMON_DEAD_MS; smProg = 0; smLastPick = 0xFF; smOwnCtr = smTouchCtr;
          } else { smLit = smSeq[smShowIdx]; smStepMs = now; }
        }
        break;
      }
      case SP_INPUT: {
        if (smTouchCtr != smOwnCtr) { smOwnCtr = smTouchCtr; if ((int32_t)(now - smDeadUntil) >= 0) simonPick(4, now); }
        if (smPhase == SP_INPUT && (uint32_t)(now - smInputMs) > (uint32_t)SIMON_INPUT_MS) simonOver(smSeq[smProg], now);
        break;
      }
      default: {                                      // SP_OVER
        uint32_t dur = (smWrong == 0xFF) ? 700u : (uint32_t)SIMON_RED_MS + (uint32_t)SIMON_DARK_MS + (uint32_t)(smRound - 1) * 2u * SIMON_BLINK_MS + 700u;
        if ((uint32_t)(now - smOverMs) >= dur) { simonEnd(); return; }
      }
    }
    uint32_t sig = (uint32_t)smPhase | ((uint32_t)smLit << 4) | ((uint32_t)(smProg & 63) << 12) | ((uint32_t)(smRound & 63) << 18) | ((uint32_t)smWrong << 24);
    if (sig != smSigLast || (uint32_t)(now - smAdvMs) >= 50) { smSigLast = sig; smAdvMs = now; syncAdvertise(); }
  } else {
    if ((uint32_t)(now - smLeaderRx) > (smPhase == SP_OVER ? 700u : 3000u)) { simonEnd(); return; }
    uint32_t sig = (smStill ? 1u : 0u) | (smHeld ? 2u : 0u) | ((uint32_t)smTouchCtr << 2);
    if (sig != smSigLast || (uint32_t)(now - smAdvMs) >= 50) { smSigLast = sig; smAdvMs = now; syncAdvertise(); }
  }
  simonRender(now);
}
#else
uint8_t simonFillPacket(uint8_t *d) { memset(d, 0, GAME_LEN); return GAME_LEN; }
void simonHandle(const struct RxPkt &) {}
void simonStep(float, uint32_t) {}
void simonStartAsLeader(uint32_t) {}
#endif

// ============================ MODE BOLAS ============================
#if BOLAS_ACTIVE

// ---- MODE BOLAS (2 balles reliées à un fil, qu'on fait tourner autour de la main) ----
//  Entrée / sortie : les boutons des 2 balles enfoncés en même temps, balles TÊTE EN BAS (comme pour changer de gamme).
//  Les 2 balles quittent alors le groupe de jonglage (autre groupe radio, BOLAS_GROUP) : les autres balles ne sont pas
//  touchées et ne les entendent plus. Les 2 balles restent synchronisées entre elles (un changement sur l'une = sur l'autre),
//  2 boutons TÊTE EN HAUT = désynchronisation / resynchronisation, comme en jonglage. Mêmes boutons qu'en jonglage :
//  appui court tête en haut = animation suivante, tête en bas = gamme suivante, appui long tête en bas = luminosité,
//  appui long tête en haut = veille (des 2 balles).
//  Montage : bouton côté fil, donc BOUTON VERS LE HAUT (vers la main) quand la balle pend.
//  Principe : le gyroscope donne la vitesse de rotation de l'orbite, l'accéléromètre donne l'angle (la gravité vue dans le
//  plan de l'orbite, une fois retirées la force centripète et l'accélération tangentielle). Un filtre complémentaire
//  garde l'angle exact entre deux mesures, et apprend l'erreur d'échelle du gyroscope. Les couleurs dépendent de
//  l'ANGLE (0 = point bas de l'orbite, compté dans le sens du mouvement), jamais du temps : l'image est toujours la même, vite ou lentement.
enum { BA_TRI = 0, BA_FIRE = 1, BA_RAINBOW = 2 };
const char *BOLAS_NAME[BOLAS_ANIMS] = {"tricolore", "feu", "arc-en-ciel"};
// Tricolore, dans le sens du mouvement : couleur 0 (avant le point bas), couleur 1 (autour du point bas), couleur 2 (après)
const uint8_t BOLAS_TRI[PAL_COUNT][3][3] = {
  {{0, 60, 255}, {255, 255, 255}, {255, 0, 0}},          // arc-en-ciel (gamme de départ) : BLEU - BLANC (en bas) - ROUGE
  {{255, 0, 0}, {255, 200, 0}, {255, 80, 0}},            // chaude : rouge - jaune - orange
  {{20, 255, 40}, {200, 255, 0}, {0, 230, 170}},         // verte : vert - citron - turquoise
  {{10, 40, 255}, {150, 240, 255}, {140, 0, 255}},       // froide : bleu - cyan clair - violet
  {{150, 0, 255}, {255, 150, 230}, {255, 0, 130}}        // violette : violet - rose clair - rose
};
float bPhi = 0, bPhiD = 0, bRate = 0, bK = 1.0f, bR = BOLAS_R_DEFAULT, bAlpha = 0, bFbF = 0, bSxx = 0, bSxt = 0, bSxx2 = 0, bKap = 0, bRatePrev = 0, bConf = 0, bAmp = 1.0f;
float bN[3] = {0, 0, 1}, bT[3] = {-1, 0, 0};          // normale de l'orbite et sens du mouvement, dans le repère de la balle
bool bInit = false;
uint32_t bGoodMs = 0, bShownKey = 0xFFFFFFFFu, bFireMs = 0;
uint8_t jAnim = 0, jPal = 0, jBri = 1;                // réglage de jonglage mis de côté pendant le mode bolas
bool jSolo = false;
uint16_t jSeq = 0, jOwner = 0;

static float bwrap(float a) {                          // ramène un angle dans ]-pi ; pi]
  while (a > 3.1415927f) a -= 6.2831853f;
  while (a <= -3.1415927f) a += 6.2831853f;
  return a;
}

void bolasPhaseReset() {
  bPhi = bPhiD = bRate = bAlpha = bRatePrev = bFbF = bSxx = bSxt = bSxx2 = bKap = bConf = 0;
  bK = 1.0f; bR = BOLAS_R_DEFAULT; bAmp = 1.0f;
  bN[0] = 0; bN[1] = 0; bN[2] = 1; bT[0] = -1; bT[1] = 0; bT[2] = 0;
  bInit = false; bGoodMs = 0; bShownKey = 0xFFFFFFFFu; bFireMs = 0;
}

// Estime l'angle de la balle sur son orbite (bPhi, radians, 0 = point bas, positif dans le sens du mouvement)
void bolasPhaseStep(float dt, uint32_t now) {
  const float *b = BUTTON_DIR;                         // le bouton regarde la main
  float wp = dot3(gWb, b);
  float wperp[3] = {gWb[0] - wp * b[0], gWb[1] - wp * b[1], gWb[2] - wp * b[2]};   // rotation sans la vrille autour du fil
  float s = norm3(wperp);
  // normale du plan de l'orbite : suit le sens de rotation dès que ça tourne franchement
  if (s > BOLAS_N_SPIN) {
    float nn[3] = {wperp[0] / s, wperp[1] / s, wperp[2] / s};
    if (dot3(nn, bN) < 0.0f) {
      if (s > BOLAS_FLIP_SPIN) {                       // rotation inversée : on se met dans le nouveau sens (l'angle devient son opposé)
        bN[0] = nn[0]; bN[1] = nn[1]; bN[2] = nn[2];
        bPhi = -bPhi; bAlpha = 0;
      }
    } else {
      float k = dt / 0.05f;
      if (k > 1.0f) k = 1.0f;
      for (int i = 0; i < 3; i++) bN[i] += (nn[i] - bN[i]) * k;
    }
    float bd = dot3(bN, b);
    for (int i = 0; i < 3; i++) bN[i] -= bd * b[i];
    normalize3(bN);
  }
  cross3(b, bN, bT);                                   // sens du mouvement : b x n
  float rate = dot3(gWb, bN);                          // vitesse de l'orbite (rad/s), signée par rapport à bN
  float dr = (rate - bRatePrev) / dt;
  bRatePrev = rate;
  float ka = dt / 0.10f;
  if (ka > 1.0f) ka = 1.0f;
  bAlpha += (dr - bAlpha) * ka;
  bRate = rate;

  // gravité vue dans le plan de l'orbite : accélération mesurée moins force centripète et accélération tangentielle
  float ft = dot3(gAb, bT), fb = dot3(gAb, b);
  // un fil jamais parfaitement dans l'axe de la balle : une part de la force centripète (proportionnelle à w^2) fuit sur l'axe tangent ; on l'apprend et on la retire
  if (fabsf(rate) > 6.0f) {
    float xq = rate * rate / G_MS2;
    float kq = dt / 1.5f;
    bSxt += ((ft - bAlpha * bR / G_MS2) * xq - bSxt) * kq;      // (sans l'accélération tangentielle, qui suit w^2 pendant une accélération)
    bSxx2 += (xq * xq - bSxx2) * kq;
    bKap = bSxt / (bSxx2 + 20.0f);
    if (bKap > 0.25f) bKap = 0.25f;
    if (bKap < -0.25f) bKap = -0.25f;
  }
  ft -= bKap * rate * rate / G_MS2;
  float x = fb - rate * rate * bR / G_MS2;
  float y = ft - bAlpha * bR / G_MS2;
  float m = sqrtf(x * x + y * y);
  bool valid = !gClip && m > 0.30f && m < 1.5f;
  float w = (m - 0.30f) / 0.40f;
  if (w < 0) w = 0;
  if (w > 1) w = 1;
  bConf = valid ? w : 0;
  // rayon de l'orbite : régression de l'accélération radiale sur w^2/g (la gravité s'y moyenne à zéro) ; pondérée par w^4,
  // donc elle ne se laisse pas tromper par une accélération ou un ralentissement rapide
  if (!gClip && fabsf(rate) > 8.0f) {
    float xg = rate * rate / G_MS2;
    float kr = dt / 1.5f;
    bFbF += (fb * xg - bFbF) * kr;
    bSxx += (xg * xg - bSxx) * kr;
    float r = (bFbF + 20.0f * BOLAS_R_DEFAULT) / (bSxx + 20.0f);
    if (r < 0.15f) r = 0.15f;
    if (r > 1.5f) r = 1.5f;
    bR = r;
  }

  bPhi = bwrap(bPhi + bK * rate * dt);                 // prédiction par le gyroscope
  if (valid) {
    float phiAcc = atan2f(y, x);
    if (!bInit || (uint32_t)(now - bGoodMs) > 1500) {
      bPhi = phiAcc; bInit = true;
    } else {
      float e = bwrap(phiAcc - bPhi);
      float tau = (fabsf(rate) < 3.0f) ? BOLAS_TAU_SLOW_S : BOLAS_TAU_FAST_S;
      float kk = dt / tau * w;
      if (kk > 0.5f) kk = 0.5f;
      bPhi = bwrap(bPhi + kk * e);
      bK += BOLAS_KI * e * rate / (rate * rate + 4.0f) * dt * w;   // erreur d'échelle du gyroscope : apprise pendant que la mesure est bonne
      if (bK < 0.90f) bK = 0.90f;
      if (bK > 1.10f) bK = 1.10f;
    }
    bGoodMs = now;
  } else if (gClip && bInit && fabsf(rate) > 6.0f && fabsf(y) < 1.5f) {
    // accéléromètre saturé sur l'axe du fil (force centripète > 16 g) : l'axe tangent, lui, ne sature pas, il donne sin(angle) :
    // on recale l'angle avec (mesure - sin(angle estimé)) x cos(angle estimé)
    float e = (y - sinf(bPhi)) * cosf(bPhi);
    float kk = dt / BOLAS_TAU_FAST_S;
    bPhi = bwrap(bPhi + kk * e);
    bK += BOLAS_KI * e * rate / (rate * rate + 4.0f) * dt;
    if (bK < 0.90f) bK = 0.90f;
    if (bK > 1.10f) bK = 1.10f;
  }
  bPhiD = bwrap(bPhi + bK * rate * BOLAS_LAT_S);       // angle au moment où la lumière sort
}

void bolasShow(uint8_t r, uint8_t g, uint8_t b) {      // n'envoie à la bande que si la couleur change
  uint32_t key = ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
  if (key == bShownKey) return;
  bShownKey = key;
  fillAll(r, g, b);
  stripShow();
}

// 1) TRICOLORE : un tiers de l'orbite pour chaque couleur, la couleur 1 (blanc) autour du point bas
void bolasRenderTri() {
  float deg = bPhiD * 57.29578f;
  int sec = (deg >= -60.0f && deg < 60.0f) ? 1 : (deg >= 60.0f ? 2 : 0);
  const uint8_t *c = BOLAS_TRI[palIdx][sec];
  bolasShow(c[0], c[1], c[2]);
}

// 3) ARC-EN-CIEL : des flashs à intervalles réguliers EN ANGLE (BOLAS_RB_FLASHES par tour), chacun d'une teinte fixée par sa position
void bolasRenderRainbow() {
  float u = bPhiD / 6.2831853f;
  if (u < 0) u += 1.0f;
  float N = (float)BOLAS_RB_FLASHES;
  float pos = u * N;
  int idx = (int)pos;
  float frac = pos - idx;
  bool slow = fabsf(bRate) < BOLAS_FLASH_MIN_RATE;     // presque à l'arrêt : couleur continue (sinon la balle serait éteinte une fois sur deux)
  if (!slow && frac >= BOLAS_RB_DUTY) { bolasShow(0, 0, 0); return; }
  float uq = slow ? u : ((float)idx + 0.5f) / N;       // une même teinte sur tout un flash
  float lo = PAL[palIdx].strobeLo, span = PAL[palIdx].strobeSpan;
  float t = span >= 359.0f ? uq : 1.0f - fabsf(2.0f * uq - 1.0f);   // spectre partiel : aller-retour (sans saut de couleur)
  float r, g, bl;
  hsvToRgb(lo + span * t, r, g, bl);
  bolasShow((uint8_t)(r * 255.0f + 0.5f), (uint8_t)(g * 255.0f + 0.5f), (uint8_t)(bl * 255.0f + 0.5f));
}

// 2) FEU : la flamme est rabattue vers l'arrière du mouvement (comme un poi enflammé), plus grande et plus chaude quand ça tourne vite ;
//    à l'arrêt (balle qui pend) : braises qui montent doucement le long du fil
void bolasFireFrame(float dt) {
  const float TWO_PI_F = 6.2831853f;
  float v = fabsf(bRate) * bR;                         // vitesse de la balle (m/s)
  float sg = v / BOLAS_FIRE_V_REF;
  if (sg > 1.0f) sg = 1.0f;
  float lean = v / BOLAS_FIRE_LEAN_REF;
  if (lean > 3.0f) lean = 3.0f;
  float cp = cosf(bPhiD), sp = sinf(bPhiD);
  float upE[3];                                        // "haut" vu dans le plan de l'orbite
  float wUp = (BOLAS_FLASH_MIN_RATE * 2.0f - fabsf(bRate)) / BOLAS_FLASH_MIN_RATE;   // presque à l'arrêt : le "haut" de l'orientation complète
  if (wUp < 0) wUp = 0;
  if (wUp > 1) wUp = 1;
  for (int k = 0; k < 3; k++) upE[k] = (cp * BUTTON_DIR[k] + sp * bT[k]) * (1.0f - wUp) + up[k] * wUp;
  normalize3(upE);
  float d[3];
  float sgn = bRate >= 0 ? 1.0f : -1.0f;
  for (int k = 0; k < 3; k++) d[k] = upE[k] - lean * sgn * bT[k];
  normalize3(d);
  flameT += dt; if (flameT > 3000.0f) flameT -= 3000.0f;
  flameAng += FLAME_SWIRL * (1.0f + 2.0f * sg) * dt;
  while (flameAng > TWO_PI_F) flameAng -= TWO_PI_F;
  flameRise += FLAME_RISE * (1.0f + 1.5f * sg) * dt;
  if (flameRise > 4000.0f) flameRise -= 4000.0f;
  float fd = dot3(bN, d);
  float fw[3] = {bN[0] - d[0] * fd, bN[1] - d[1] * fd, bN[2] - d[2] * fd};
  if (norm3(fw) < 0.2f) { fw[0] = bT[0]; fw[1] = bT[1]; fw[2] = bT[2]; }
  normalize3(fw);
  float rt[3];
  cross3(d, fw, rt);
  float Hf = 0.95f + 0.55f * sg;                       // hauteur de la flamme
  float amp = FLAME_AMP * (1.0f + sg);
  float breath = 1.0f + FLAME_FLICKER * (vnoise(flameRise * 0.7f, 21) - 0.5f) * 2.0f;
  float energy = 0.60f + 0.40f * sg;
  float up_k = 1.0f - expf(-dt / FLAME_TAU_UP_S);
  float dn_k = 1.0f - expf(-dt / (FLAME_TAU_DOWN_S * (1.0f - 0.5f * sg)));
  for (int i = 0; i < NUM_LEDS; i++) {
    float X = dot3(ledDir[i], fw);
    float Y = dot3(ledDir[i], d);
    float Z = dot3(ledDir[i], rt);
    float y01 = 0.5f + 0.5f * Y;
    float th = flameAng + FLAME_TWIST * Y;
    float c = cosf(th), s = sinf(th);
    float xr = X * c - Z * s, zr = X * s + Z * c;
    float n = fbm3(xr * FLAME_SCALE, Y * FLAME_SCALE - flameRise, zr * FLAME_SCALE, 3);
    float uu = y01 + (n - 0.5f) * amp * (0.35f + 0.65f * y01);
    float P = smooth01(1.0f - uu / Hf);
    float target = FLAME_TOP_HEAT + (1.0f - FLAME_TOP_HEAT) * P * breath;
    target = target * energy + 0.25f * sg * P;
    target += 0.6f * flameSparkOf(i, y01);
    if (target > 1.0f) target = 1.0f;
    if (target < 0.0f) target = 0.0f;
    if (flameSnap) flameHeat[i] = target;
    else flameHeat[i] += (target - flameHeat[i]) * (target > flameHeat[i] ? up_k : dn_k);
  }
  flameSnap = false;
  float lvl = BRIGHTNESS / 255.0f;
  for (int i = 0; i < NUM_LEDS; i++) {
    float r, g, bl;
    float hh = flameHeat[i];
    hh += FLAME_CONTRAST * (smooth01(hh) - hh);
    flamePalette(hh, r, g, bl);
    float k = ledGain[i] * lvl;
    strip.setPixelColor(i, dith(r * k), dith(g * k), dith(bl * k));
  }
  stripShow();
}

void bolasSetAnim(uint8_t pos) {                       // changement net (animation du mode bolas)
  animPos = pos;
#if PAL_RESET_ON_MODE_CHANGE
  palIdx = 0;
#endif
  flameReset();
  bShownKey = 0xFFFFFFFFu;
  applyLevel();
  needShow = true;
#if DEBUG_SERIAL
  if (Serial) { Serial.print("== Bolas : "); Serial.println(BOLAS_NAME[pos]); }
#endif
}

// Appelée à chaque calcul (400 Hz) à la place de renderJuggling()
void bolasStep(float dt, uint32_t now) {
  bolasPhaseStep(dt, now);
  if (needShow) { bShownKey = 0xFFFFFFFFu; needShow = false; flameSnap = true; }
  if (animPos == BA_TRI) bolasRenderTri();
  else if (animPos == BA_RAINBOW) bolasRenderRainbow();
  else if ((uint32_t)(now - bFireMs) >= (uint32_t)FLAME_FRAME_MS) {
    float fdt = bFireMs ? (float)(now - bFireMs) * 1e-3f : FLAME_FRAME_MS * 1e-3f;
    bFireMs = now;
    if (fdt > 0.05f) fdt = 0.05f;
    bolasFireFrame(fdt);
  }
}

// Entrée dans le mode bolas, ou retour au jonglage (même geste : 2 boutons tête en bas)
void bolasToggle() {
  if (!bolasOn) {
    jAnim = animPos; jPal = palIdx; jBri = brightIdx; jSolo = syncSolo; jSeq = syncSeq; jOwner = syncOwner;
    bolasOn = true; grpRxMs = millis();
    syncGroup = BOLAS_GROUP;
    syncSolo = false; syncSeq = 0; syncOwner = 0; kSeen = false;
    animPos = 0; palIdx = 0; brightIdx = 1;
    bolasPhaseReset();
    flameReset();
    syncLog(L_BOLAS, 1, syncGroup);
  } else {
    bolasOn = false; grpRxMs = millis();
    syncGroup = SYNC_GROUP;
    syncSolo = jSolo; syncSeq = jSeq; syncOwner = jOwner; kSeen = false;
    animPos = jAnim; anim = ANIM_ORDER[animPos]; palIdx = jPal; brightIdx = jBri;
    apexReset();
    solidInit = false;
    syncLog(L_BOLAS, 0, syncGroup);
  }
  memset(peers, 0, sizeof(peers));                     // on ne connaît plus personne : les balles de l'autre groupe sont oubliées
  memset(dups, 0, sizeof(dups));
  syncSleepCmd = false; gMatched = false; gPending = false;
  applyLevel();
  needShow = true;
  syncStartBurst();
  gestureFlash(3);                                     // 3 flashs blancs : changement de mode (bolas <-> jonglage)
}
#else
void bolasSetAnim(uint8_t) {}
void bolasToggle() {}
void bolasStep(float, uint32_t) {}
#endif

#else
static bool gameOn = false;
static uint8_t gameKind = 0;
static bool reflexFast = false;
static inline void reflexStep(float, uint32_t) {}
static inline void simonStep(float, uint32_t) {}
static inline void bolasToggle() {}
static inline void bolasStep(float, uint32_t) {}
static inline void gameStep(float, uint32_t) {}
static inline void syncBegin() {}
static inline void syncLocalChanged() {}
static inline void synccolFire() { kCtr = (uint8_t)(kCtr + 1); kIdx = (uint8_t)((kIdx + 1) % 5); }
static inline void syncSleepAll() {}
static inline void syncChargeBegin() {}
static inline void phoneChargeTick(uint32_t) {}
static inline void syncChargeAdvertise(uint16_t) {}
static inline bool syncChargePoll(uint16_t*, uint16_t*, uint32_t*) { return false; }
static inline void syncPoll() {}
static inline void syncStop() {}
static bool gestConsumed = false;
static inline void syncButtonEdge() {}
static inline void gestureTick() {}
#endif

// ============================ DEEP SLEEP ============================
void flashDeepPowerDown() {
#ifdef HAVE_FLASH_DPD
  flash.begin();
  flashTransport.runCommand(0xB9);
  delay(10);
  flash.end();
#endif
}

void enterSystemOff() {
  if (Serial) Serial.println("Deep sleep... (appui court pour reveiller)");
  while (digitalRead(BTN_PIN) == LOW) delay(10);   // attend le relâchement
  delay(100);
  nrf_gpio_cfg_default(GPIO_CHG);                  // rend les broches de charge à l'état par défaut
  nrf_gpio_cfg_default(GPIO_HICHG);
  syncStop();
  ledsPower(false);
  imuSleep();
#if VBAT_DISABLE_IN_SLEEP
  digitalWrite(VBAT_ENABLE, HIGH);
#endif
  flashDeepPowerDown();
  if (Serial) Serial.flush();
  delay(50);
  nrf_gpio_cfg_sense_input(GPIO_BTN, NRF_GPIO_PIN_PULLUP, NRF_GPIO_PIN_SENSE_LOW);
  uint8_t sd = 0;
  sd_softdevice_is_enabled(&sd);
  if (sd) sd_power_system_off(); else NRF_POWER->SYSTEMOFF = 1;
  while (1) { __WFE(); }
}

void goToSleep() {                                 // 3 flashs rouges puis deep sleep
  ledsPower(true);                                 // (en mode charge les LED peuvent être coupées : on les rallume pour les flashs)
  setStripLevel(BRIGHTNESS);
  for (int k = 0; k < 3; k++) {
    fillAll(255, 0, 0); stripShow(); delay(120);
    strip.clear(); stripShow(); delay(120);
  }
  enterSystemOff();
}

// ============================ BOUTON ============================
bool btnDown = false, longDone = false, btnInDownZone = false;
uint32_t btnT = 0, lastEdge = 0;

void handleButton() {
  bool pressed = (digitalRead(BTN_PIN) == LOW);
  uint32_t now = millis();
  if (pressed && !btnDown && now - lastEdge > DEBOUNCE_MS) {
    btnDown = true; longDone = false; btnT = now; lastEdge = now;
    btnInDownZone = (dot3(BUTTON_DIR, up) < BTN_DOWN_COS);   // bouton bien tourné vers le bas au moment où on l'enfonce ?
    gestConsumed = false;
    syncButtonEdge();                                         // les autres balles savent tout de suite que mon bouton est enfoncé
  } else if (!pressed && btnDown && now - lastEdge > DEBOUNCE_MS) {
    btnDown = false; lastEdge = now;
    syncButtonEdge();
    if (!longDone && !gestConsumed && !gameOn) {              // appui court (sauf s'il a servi à un geste à 2 boutons, ou pendant un jeu)
      if (btnInDownZone) cyclePalette();                         // bouton vers le bas : gamme de couleurs suivante
      else setAnimation((animPos + 1) % animCount());             // sinon : animation suivante
      syncLocalChanged();                                        // les autres balles suivent
    }
  }
  if (btnDown && !longDone && !gestConsumed && !gameOn && now - btnT >= LONG_PRESS_MS) {
    longDone = true;
    if (btnInDownZone) { cycleBrightness(); syncLocalChanged(); }   // bouton vers le bas : luminosité suivante (les autres balles suivent)
    else { syncSleepAll(); goToSleep(); }              // sinon : deep sleep (de toutes les balles)
  }
}

// ============================ MODE CHARGE ============================
// Retourne sur un appui court (on passe alors aux animations). Un appui long ou le retrait du
// câble USB mettent la balle en veille. La carte garde l'IMU éteint : consommation minimale.
// Cycle de CHARGE_ON_S + CHARGE_OFF_S : respiration (LED alimentées), puis LED éteintes (TPS coupé) avec mesure
// en fin de pause. Le cycle est piloté par une "phase" alignable sur les autres balles. Charge terminée : LED éteintes.
#if CHARGE_ACTIVE
static inline void apaByte(uint8_t v) {
#if USE_HW_SPI
  SPI.transfer(v);
#else
  for (int i = 7; i >= 0; i--) {
    digitalWrite(STRIP_DATA_PIN, (v >> i) & 1);
    digitalWrite(STRIP_CLK_PIN, HIGH);
    digitalWrite(STRIP_CLK_PIN, LOW);
  }
#endif
}

// Même couleur (r, g, b entre 0 et 1) sur les 26 LED, à la fraction k (0..1) de la pleine puissance.
// Trame APA102 écrite à la main : on choisit le réglage de luminosité matériel (5 bits, CHARGE_GLOBAL)
// et chaque couleur est arrondie (jamais tirée au hasard : pas de scintillement).
void chargeShow(float r, float g, float b, float k) {
  if (!ledsPowered) return;
  float sc = k * 255.0f * 31.0f / (float)CHARGE_GLOBAL;       // pleine puissance = global 31 x 255
  float v[3] = {r * sc, g * sc, b * sc};
  for (int i = 0; i < 3; i++) { if (v[i] < 0) v[i] = 0; if (v[i] > 255) v[i] = 255; }
  uint8_t px[3];                                              // ordre d'envoi des couleurs selon STRIP_ORDER
  px[STRIP_ORDER & 3] = (uint8_t)(v[0] + 0.5f);
  px[(STRIP_ORDER >> 2) & 3] = (uint8_t)(v[1] + 0.5f);
  px[(STRIP_ORDER >> 4) & 3] = (uint8_t)(v[2] + 0.5f);
#if USE_HW_SPI
  SPI.beginTransaction(SPISettings(8000000, MSBFIRST, SPI_MODE0));
#endif
  for (int i = 0; i < 4; i++) apaByte(0x00);                   // début de trame
  for (int n = 0; n < NUM_LEDS; n++) {
    apaByte(0xE0 | CHARGE_GLOBAL);                             // 111 + luminosité matérielle 5 bits
    apaByte(px[0]); apaByte(px[1]); apaByte(px[2]);
  }
  for (int i = 0; i < (NUM_LEDS + 15) / 16; i++) apaByte(0xFF);   // fin de trame
#if USE_HW_SPI
  SPI.endTransaction();
#endif
}

// Écart de phase (ms, signé) à appliquer pour s'aligner sur la phase annoncée par une autre balle.
// Petite erreur : on corrige au quart (pas de saut visible, le bruit de réception est lissé) ; grosse erreur : d'un coup.
int32_t chargePhaseCorrection(uint32_t phaseNow, uint32_t pkPhase, uint32_t sinceRx, uint32_t cyc) {
  int32_t target = (int32_t)((pkPhase + (uint32_t)CHARGE_SYNC_LATENCY_MS + sinceRx) % cyc);
  int32_t err = target - (int32_t)phaseNow;
  if (err > (int32_t)(cyc / 2)) err -= (int32_t)cyc;
  if (err < -(int32_t)(cyc / 2)) err += (int32_t)cyc;
  int32_t a = err < 0 ? -err : err;
  return a > 150 ? err : err / 4;
}

void chargeMode() {
  if (Serial) Serial.println("== MODE CHARGE (USB detecte) : appui court = animations, appui long = veille");
  nrf_gpio_cfg_input(GPIO_CHG, NRF_GPIO_PIN_PULLUP);          // LOW = en charge
#if CHARGE_HIGH_CURRENT
  nrf_gpio_cfg_output(GPIO_HICHG);
  nrf_gpio_pin_clear(GPIO_HICHG);                             // 100 mA
#endif
#if CHARGE_SYNC_ACTIVE
  syncChargeBegin();                                          // Bluetooth : respiration alignée avec les autres balles
#endif
  const uint32_t ON_MS  = (uint32_t)(CHARGE_ON_S * 1000.0f);
  const uint32_t CYC_MS = ON_MS + (uint32_t)(CHARGE_OFF_S * 1000.0f);
  float v = readBattery();                                    // LED éteintes : tension sans charge
  bool charging = (nrf_gpio_pin_read(GPIO_CHG) == 0);
  float vF = v;                                               // tension filtrée
  bool full = !charging && v >= CHARGE_FULL_V;
  battUsb = true; battUpdate(v, false); if (full) battPct = 100;   // V45 : niveau annoncé (pleine = 100 %, le chargeur le signale)
  float hue = 120.0f * batteryPercent(vF) / 100.0f;           // couleur = niveau de batterie (rouge -> vert), changée seulement LED éteintes
  uint32_t t0 = millis();
  uint32_t chOff = CYC_MS - (t0 % CYC_MS);                    // phase du cycle = (millis + chOff) % CYC_MS ; 0 au démarrage
  uint32_t tToggle = t0 - 1000, tMeasure = t0, tPress = 0, tUsbLost = 0, tPrint = 0;
#if CHARGE_SYNC_ACTIVE
  uint32_t tAdv = 0;
#endif
  bool measured = true;                                       // mesure déjà faite au démarrage
  bool down = false;
  for (;;) {
    uint32_t now = millis();
    // 1) câble retiré (confirmé 300 ms) : on s'éteint
    if (!usbPowered()) {
      if (!tUsbLost) tUsbLost = now;
      else if (now - tUsbLost > 300) { goToSleep(); }
    } else tUsbLost = 0;
    // 2) bouton : appui court = quitter, appui long = veille
    bool pressed = (digitalRead(BTN_PIN) == LOW);
    if (pressed && !down) { down = true; tPress = now; }
    else if (!pressed && down) {
      down = false;
      if (now - tPress > DEBOUNCE_MS && now - tPress < LONG_PRESS_MS) {
        nrf_gpio_cfg_default(GPIO_CHG);
        nrf_gpio_cfg_default(GPIO_HICHG);
        ledsPower(true);
        setStripLevel(BRIGHTNESS);
        lastEdge = millis();
        return;
      }
    }
    if (down && now - tPress >= LONG_PRESS_MS) goToSleep();

    // 3) phase du cycle, alignée sur la balle de référence (identifiant le plus grand) quand on l'entend
    uint32_t phase = (now + chOff) % CYC_MS;
#if CHARGE_SYNC_ACTIVE
    if (now - tAdv >= (uint32_t)CHARGE_SYNC_ADV_MS) { tAdv = now; syncChargeAdvertise((uint16_t)phase); }
    uint16_t who = 0, pk = 0; uint32_t rms = 0;
    if (syncChargePoll(&who, &pk, &rms) && who > syncMyId && pk < CYC_MS) {
      int32_t corr = chargePhaseCorrection(phase, pk, now - rms, CYC_MS);
      chOff = (uint32_t)((int32_t)chOff + corr + (int32_t)CYC_MS) % CYC_MS;
      phase = (now + chOff) % CYC_MS;
    }
#endif
    bool inOn = phase < ON_MS;
    phoneChargeTick(now);                                   // V45 : téléphone connecté pendant la charge : niveau de batterie des balles

    // 4) LED alimentées seulement pendant la respiration (TPS22919 à LOW le reste du temps) ; jamais si pleine
    bool wantPower = !full && inOn;
    if (wantPower != ledsPowered && now - tToggle >= 150) { ledsPower(wantPower); tToggle = now; }

    // 5) mesure : LED coupées depuis au moins 1 s, tout à la fin de la pause (ou toutes les 30 s si pleine)
    if (inOn) measured = false;
    bool dark = !ledsPowered && (now - tToggle >= 1000);
    bool doMeasure = false;
    if (dark) {
      if (!full) doMeasure = (!measured && phase >= CYC_MS - 60);
      else doMeasure = (now - tMeasure >= (uint32_t)CHARGE_FULL_RECHECK_S * 1000UL);
    }
    if (doMeasure) {
      v = readBattery();                                      // LED coupées depuis plusieurs secondes : batterie au calme
      charging = (nrf_gpio_pin_read(GPIO_CHG) == 0);
      vF += 0.5f * (v - vF);
      full = !charging && v >= CHARGE_FULL_V;
      battUsb = true; battUpdate(v, false); if (full) battPct = 100;
      hue = 120.0f * batteryPercent(vF) / 100.0f;
      measured = true;
      tMeasure = now;
    }

    // 6) affichage (uniquement pendant la respiration)
    if (ledsPowered && inOn) {
      float f;
      if (!charging && !full) f = ((phase / 125) % 2) ? 1.0f : 0.0f;   // USB branché mais pas de charge : clignote vite
      else {
        float sn = 0.5f - 0.5f * cosf(6.2831853f * (float)phase / (float)ON_MS);   // 0 -> 1 -> 0
        f = sn * sn;                                          // sombre aux extrémités, pic doux
      }
      float r, g, b;
      hsvToRgb(hue, r, g, b);
      chargeShow(r, g, b, f * (float)CHARGE_LEVEL / 255.0f);
    }
    if (Serial && now - tPrint >= 1000) {
      tPrint = now;
      Serial.print("CHARGE | tension batterie (LED coupees) : "); Serial.print(v, 3); Serial.print(" V (~");
      Serial.print(full ? 100 : (int)batteryPercent(v)); Serial.print(" %) | chargeur : ");   // le chargeur dit "terminée" : 100 %, quel que soit l'écart de lecture
      Serial.print(charging ? "en charge" : "charge terminee/absente");
      Serial.print(" | etat : "); Serial.println(full ? "pleine (LED eteintes)" : (ledsPowered && inOn ? "respiration" : "pause (LED coupees)"));
    }
    delay(8);
  }
}
#endif

// ============================ SURVEILLANCE BATTERIE ============================
void checkBattery(uint32_t now) {                        // V44 : en étapes, sans delay() : la boucle continue de tourner (annonces reçues, chocs)
  static uint32_t t = 0, tStep = 0, acc = 0;
  static uint8_t low = 0, st = 0, n = 0;
  if (st == 0) {
    if (now - t < 10000) return;
    t = now;
    analogReadResolution(12);
    analogReference(AR_INTERNAL_3_0);
    digitalWrite(VBAT_ENABLE, LOW);                     // le pont diviseur est mis en service ; on laisse 5 ms avant la première mesure
    tStep = now; st = 1;
    return;
  }
  if (st == 1) {
    if (now - tStep < 5) return;
    acc = 0; n = 0; st = 2; tStep = now - 2;
  }
  if (now - tStep < 2) return;                          // une mesure toutes les 2 ms (8 mesures, comme avant)
  tStep = now;
  acc += analogRead(PIN_VBAT);
  if (++n < 8) return;
  st = 0;
  float v = (acc / 8.0f) * 3.0f / 4095.0f * (1510.0f / 510.0f) * VBAT_CAL;
#if DEBUG_SERIAL
  if (Serial) { Serial.print("Batterie : "); Serial.print(v, 3); Serial.println(" V (LED allumees)"); }
#endif
  battUpdate(v, true);                                  // V45 : niveau annoncé (indicatif : mesuré LED allumées)
  if (v > 2.0f && v < LOW_BATT_V) {
    if (++low >= 3) goToSleep();                        // batterie presque vide : on protège l'accu
  } else low = 0;
}

// ============================ MODE 2 : CALIBRATION DES AXES ============================
#if BUILD_MODE == 2

bool measureAccel(float out[3]) {                       // moyenne sur ~0,6 s, balle immobile
  float s[3] = {0, 0, 0}, s2[3] = {0, 0, 0};
  int n = 0;
  for (int i = 0; i < 150; i++) {
    float w[3], a[3];
    if (imuReadAll(w, a)) {
      for (int k = 0; k < 3; k++) { s[k] += a[k]; s2[k] += a[k] * a[k]; }
      n++;
    }
    delay(3);
  }
  if (n < 100) return false;
  for (int k = 0; k < 3; k++) {
    out[k] = s[k] / n;
    float var = s2[k] / n - out[k] * out[k];
    if (var > 0.03f * 0.03f) return false;              // trop de mouvement
  }
  float m = norm3(out);
  return (m > 0.9f && m < 1.1f);
}

void getPose(const char *msg, float out[3]) {
  for (;;) {
    Serial.println();
    Serial.println(msg);
    Serial.println("   -> quand c'est en place, appuie sur le bouton, relache, puis NE BOUGE PLUS.");
    fillAll(0, 0, 60); stripShow();                     // bleu : en attente du bouton
    while (digitalRead(BTN_PIN) == HIGH) delay(10);
    delay(30);
    while (digitalRead(BTN_PIN) == LOW) delay(10);
    fillAll(60, 25, 0); stripShow();                    // orange : ne bouge plus
    delay(1500);
    if (measureAccel(out)) {
      fillAll(0, 80, 0); stripShow(); delay(300);
      Serial.print("   mesure OK : "); Serial.print(out[0], 3); Serial.print(" ");
      Serial.print(out[1], 3); Serial.print(" "); Serial.println(out[2], 3);
      return;
    }
    fillAll(80, 0, 0); stripShow(); delay(300);
    Serial.println("   mesure refusee (balle en mouvement ?). On recommence.");
  }
}

void printRow(const float *r, bool last) {
  Serial.print("{"); Serial.print(r[0], 4); Serial.print("f,");
  Serial.print(r[1], 4); Serial.print("f,"); Serial.print(r[2], 4); Serial.print("f}");
  Serial.print(last ? " }" : ", ");
}

void runCalibration() {
  uint32_t t0 = millis();
  while (!Serial) {                                      // il faut le moniteur série
    fillAll(((millis() - t0) / 400) % 2 ? 40 : 0, 0, 0); stripShow();
    delay(20);
  }
  Serial.println();
  Serial.println("===== CALIBRATION DES AXES (3 poses) =====");
  float a1[3], a2[3], a3[3];
  getPose("POSE 1 : balle IMMOBILE, extremite HAUTE (cote des LED 1, 9 et 17) vers le plafond.", a1);
  getPose("POSE 2 : la bande 1-8 (LED 1 a 8) tournee vers le plafond (LED vers le haut).", a2);
  getPose("POSE 3 : la bande 9-16 (LED 9 a 16) tournee vers le plafond.", a3);

  float X[3], Y[3], Z[3];
  for (int k = 0; k < 3; k++) Y[k] = a1[k];
  normalize3(Y);
  float d = dot3(a2, Y);
  for (int k = 0; k < 3; k++) X[k] = a2[k] - d * Y[k];
  if (norm3(X) < 0.3f) {
    Serial.println("ERREUR : les poses 1 et 2 sont trop proches. Relance la calibration.");
    while (1) delay(1000);
  }
  normalize3(X);
  cross3(X, Y, Z);
  for (int k = 0; k < 3; k++) { M[0][k] = X[k]; M[1][k] = Y[k]; M[2][k] = Z[k]; }

  float b3[3];
  mulM(a3, b3);
  normalize3(b3);
  float ang = atan2f(b3[2], b3[0]) / DEG2RAD;
  faceBSign = (b3[2] >= 0) ? 1 : -1;
  Serial.println();
  Serial.println("===== RESULTAT : recopie ces 2 lignes dans les reglages du sketch =====");
  Serial.print("#define IMU_TO_BALL { ");
  printRow(M[0], false); printRow(M[1], false); printRow(M[2], true);
  Serial.println();
  Serial.print("#define FACE_B_SIGN "); Serial.println(faceBSign);
  Serial.println("========================================================================");
  Serial.print("Controle : angle mesure de la bande B = "); Serial.print(ang, 0);
  Serial.println(" deg (attendu +120 ou -120)");
  if (fabsf(fabsf(ang) - 120.0f) > 25.0f || fabsf(b3[1]) > 0.35f)
    Serial.println("  ATTENTION : valeur eloignee de +-120. Refais la calibration en tenant bien la balle.");
  Serial.println("Ensuite mets BUILD_MODE a 0 et televerse a nouveau.");
  Serial.println("En attendant, la balle fonctionne avec cette calibration : tu peux deja tester.");
  fillAll(0, 0, 0); stripShow();
  delay(1500);
}
#endif

// ============================ MODE 1 : DÉFILÉ DES LED ============================
#if BUILD_MODE == 1
void loopWalk() {
  static uint32_t t = 0;
  static int i = -1;
  uint32_t now = millis();
  if (now - t < 700) return;
  t = now;
  i++;
  if (i > NUM_LEDS) i = -1;                              // pause (tout éteint) entre les tours
  strip.clear();
  if (i >= 0 && i < NUM_LEDS) {
    int led = i + 1;
    uint8_t r = 0, g = 0, b = 0;
    if (led == 17 || led == 18 || led == 26) { r = 255; b = 255; }   // extrémités : magenta
    else if (led <= 8)  { r = 255; }                                  // bande A : rouge
    else if (led <= 16) { g = 255; }                                  // bande B : vert
    else                { b = 255; }                                  // bande C : bleu
    strip.setPixelColor(i, r, g, b);
    if (Serial) { Serial.print("LED "); Serial.println(led); }
  }
  stripShow();
}
#endif

// ============================ ANIMATIONS DE JONGLE : AFFICHAGE ============================
// Affiche l'animation choisie (anim) d'après le suivi de vol (apexStep) et l'orientation. Appelée par loopGravity().
void renderJuggling(float dt, uint32_t now) {
  if (anim == ANIM_GRAVITY) {
    apexStep(dt, now);                                   // suivi du vol : sert à inverser les couleurs au sommet
    sloshStep(dt);
    renderGravity();
  }
  else if (anim == ANIM_FLAME) {
    flameMotionStep(dt);
    if ((uint32_t)(now - flameLastMs) >= (uint32_t)FLAME_FRAME_MS) {
      float fdt = flameLastMs ? (float)(now - flameLastMs) * 1e-3f : FLAME_FRAME_MS * 1e-3f;
      flameLastMs = now;
      if (fdt > 0.05f) fdt = 0.05f;
      flameFrame(fdt);
    }
  } else {
    apexStep(dt, now);
    if (anim == ANIM_APEX) renderApex(now);
    else if (anim == ANIM_HANDAIR) {
      setSolidTarget(fstate == FS_FLIGHT ? PAL[palIdx].air : PAL[palIdx].hand, now);
      renderSolid(now);
    } else if (anim == ANIM_PARABOLA) {                // teinte : 0 au lâcher -> 1 au sommet -> 0 à la réception (miroir)
      float x = 0;
      if (fstate == FS_FLIGHT && flightApexT > 0) {
        x = 1.0f - fabsf(flightApexT - tFlight) / flightApexT;
        if (x < 0) x = 0;
        if (x > 1) x = 1;
      }
      float r, g, b;
      hsvToRgb(PAL[palIdx].arcLo + PARABOLA_SPAN_DEG * x, r, g, b);
      uint8_t c[3] = {(uint8_t)(r * 255.0f + 0.5f), (uint8_t)(g * 255.0f + 0.5f), (uint8_t)(b * 255.0f + 0.5f)};
      setSolidTarget(c, now);
      renderSolid(now);
    } else if (anim == ANIM_HEIGHT) {                  // V43 : main = couleur de la gamme ; en l'air = couleur unie selon la hauteur du lancer
      setSolidTarget(fstate == FS_FLIGHT ? PAL[palIdx].hgt[heightCls] : PAL[palIdx].hand, now);
      renderSolid(now);
    } else if (anim == ANIM_SPEED) {
      if (fstate == FS_FLIGHT) {                       // une seule couleur pendant tout le vol : celle du lancer
        float hgt = throwSpeed * throwSpeed / (2.0f * G_MS2);          // hauteur prévue (m)
        float x = (hgt - SPEED_H_MIN_M) / (SPEED_H_MAX_M - SPEED_H_MIN_M);
        if (x < 0) x = 0;
        if (x > 1) x = 1;
        float r, g, b;
        hsvToRgb(SPEED_HUE_LOW + (SPEED_HUE_HIGH - SPEED_HUE_LOW) * x, r, g, b);
        uint8_t c[3] = {(uint8_t)(r * 255.0f + 0.5f), (uint8_t)(g * 255.0f + 0.5f), (uint8_t)(b * 255.0f + 0.5f)};
        setSolidTarget(c, now);
      } else setSolidTarget(COLOR_SPEED_HAND, now);
      renderSolid(now);
    } else if (anim == ANIM_STROBE) {
      if (fstate == FS_FLIGHT) {
        strobeWasFlight = true;
#if STROBE_APEX_MS > 0
        if (!strobeApexDone && flightApexT > 0 && tFlight >= flightApexT) {   // sommet de la parabole : flash blanc
          strobeApexDone = true;
          strobeApexLeft = STROBE_APEX_MS * 0.001f;
          setStripLevel(STROBE_LEVEL);
          uint8_t w = (uint8_t)(255.0f * STROBE_APEX_LEVEL + 0.5f);
          for (int i = 0; i < NUM_LEDS; i++) strip.setPixelColor(i, w, w, w);
          stripShow();
        } else if (strobeApexLeft > 0) {               // le flash du sommet est affiché : on attend sa fin
          strobeApexLeft -= dt;
          if (strobeApexLeft <= 0) { strip.clear(); stripShow(); }
        } else
#endif
        if (++strobeTick >= (uint8_t)STROBE_EVERY) { strobeTick = 0; strobeFlight(); }   // flash arc-en-ciel (un calcul sur STROBE_EVERY)
      } else {
        strobeTick = (uint8_t)(STROBE_EVERY - 1);       // le premier flash du prochain vol part tout de suite
        if (strobeWasFlight) {                         // retour dans la main : on réaffiche la couleur fixe
          strobeWasFlight = false;
          setStripLevel(BRIGHTNESS);
          needShow = true;
        }
        setSolidTarget(PAL[palIdx].strobeHand, now);
        renderSolid(now);
      }
    } else if (anim == ANIM_SOLID) {                   // couleur fixe
      setSolidTarget(PAL[palIdx].solid, now);
      renderSolid(now);
    } else if (anim == ANIM_FLASHES) {                 // V45/V46 : flashs lancer / sommet / réception, 5 couleurs puis pastel
      flashesShow(dt, now);
    } else if (anim == ANIM_RAINBOW) {                 // V46 : éteinte dans la main, arc-en-ciel en l'air
      rainbowShow(now);
    } else if (anim == ANIM_SYNCCOL) {                 // V44 : toutes les balles changent de couleur à chaque réception (la leur ou celle d'une autre)
      if (catchEvent) { catchEvent = false; synccolFire(); }
      synccolShow(now);
    } else {                                           // ANIM_CATCH : on change de couleur à chaque réception
      if (catchEvent) { catchEvent = false; altIdx ^= 1; }
      setSolidTarget(altIdx ? PAL[palIdx].altB : PAL[palIdx].altA, now);
      renderSolid(now);
    }
  }
}

// ============================ MODE 0 : BOUCLE NORMALE ============================
// IMU + orientation, puis : animation de jonglage (renderJuggling) OU jeu en cours (gameStep).
void loopGravity() {
  static uint32_t lastUs = 0, tDbg = 0;
  uint32_t nowUs = micros();
  uint32_t period = reflexFast ? (uint32_t)REFLEX_LOOP_US : bolasOn ? (uint32_t)BOLAS_LOOP_US : ((anim == ANIM_STROBE && fstate == FS_FLIGHT) ? (uint32_t)STROBE_LOOP_US : ((anim == ANIM_SYNCCOL || anim == ANIM_FLASHES) && !gameOn) ? (uint32_t)SYNCCOL_LOOP_US : (uint32_t)LOOP_US);
  if ((uint32_t)(nowUs - lastUs) < period) return;
  float dt = (uint32_t)(nowUs - lastUs) * 1e-6f;
  lastUs = nowUs;
  if (dt > 0.05f) dt = 0.05f;

  if (!imuOk) {                                          // IMU absent : rouge clignotant
    uint8_t v = ((millis() / 300) % 2) ? 60 : 0;
    fillAll(v, 0, 0); stripShow();
    return;
  }
  float w[3], a[3];
  if (!imuReadAll(w, a)) return;

  // suivi lent du biais du gyroscope quand la balle est vraiment immobile
  float am = norm3(a);
  bool still = fabsf(am - 1.0f) < 0.05f;
  for (int k = 0; k < 3; k++) if (fabsf(w[k] - gyroBias[k]) > 3.0f) still = false;
  if (still) for (int k = 0; k < 3; k++) gyroBias[k] += 0.002f * (w[k] - gyroBias[k]);
  for (int k = 0; k < 3; k++) w[k] -= gyroBias[k];

  orientationStep(w, a, dt);
  uint32_t now = millis();
  if (gameOn) { if (gameKind == 1) reflexStep(dt, now); else if (gameKind == 2) simonStep(dt, now); else gameStep(dt, now); }   // partie en cours : le jeu a les LED
  else if (bolasOn) bolasStep(dt, now);                 // mode bolas : angle de l'orbite + animation de bolas
  else renderJuggling(dt, now);                         // sinon : animation de jonglage

#if DEBUG_SERIAL
  if (now - tDbg > 500 && Serial) {
    tDbg = now;
    Serial.print("haut(balle)= "); Serial.print(up[0], 2); Serial.print(" ");
    Serial.print(up[1], 2); Serial.print(" "); Serial.print(up[2], 2);
    Serial.print("   |a|= "); Serial.print(dbgAm, 2);
    Serial.print(" g   |w|= "); Serial.print(dbgW, 0);
    Serial.print(" dps   confiance accel= "); Serial.print(dbgK > 0 ? "oui" : "non");
    if (anim == ANIM_FLAME) {
      Serial.print("   flamme : B= "); Serial.print(flameB, 2); Serial.print(" agit= "); Serial.print(flameAgit, 2);
      Serial.print(" vent= "); Serial.print(norm3(windV), 1); Serial.print(" m/s");
    } else if (anim != ANIM_GRAVITY) { Serial.print("   vz= "); Serial.print(vz, 2); Serial.print(" m/s"); }
    Serial.println();
  }
#endif
#if CHARGE_ACTIVE
  if (fstate == FS_HOLD) {                               // câble branché pendant l'utilisation : redémarrage en mode charge
    static uint32_t tUsb = 0;
    if (now - tUsb > 500) {
      tUsb = now;
      bool u = usbPowered();
      if (u && !usbWasPresent) { if (Serial) Serial.println("USB branche : mode charge"); NVIC_SystemReset(); }
      usbWasPresent = u;
    }
  }
#endif
  if (fstate == FS_HOLD && !gameOn) checkBattery(now);   // pas de mesure (21 ms de blocage) pendant un vol, ni pendant une manche de jeu ou de réflexe
}

// ============================ SETUP / LOOP ============================
void setup() {
  pinMode(TPS_ON_PIN, OUTPUT);
  digitalWrite(TPS_ON_PIN, LOW);
  pinMode(BTN_PIN, INPUT_PULLUP);
  pinMode(VBAT_ENABLE, OUTPUT);
  pinMode(PIN_VBAT, INPUT);

  // Le bouton de réveil est peut-être encore enfoncé : on attend son relâchement
  uint32_t tw = millis();
  while (digitalRead(BTN_PIN) == LOW && millis() - tw < 3000) delay(10);
  lastEdge = millis();

  uint32_t resetReason = NRF_POWER->RESETREAS;
  NRF_POWER->RESETREAS = 0xFFFFFFFF;
  bool usbNow = usbPowered();
  usbWasPresent = usbNow;
  bool serialStarted = false;
  strip.setBrightness(BRIGHTNESS);
#if CHARGE_ACTIVE
  // Réveil provoqué par le retrait du câble (et pas par le bouton) : on se rendort sans rien allumer
  if ((resetReason & POWER_RESETREAS_VBUS_Msk) && !usbNow && digitalRead(BTN_PIN) == HIGH) enterSystemOff();
  if (usbNow) {                                          // câble branché : mode charge, sans IMU ni animations
    Serial.begin(115200);
    serialStarted = true;
    uint32_t tc = millis();
    while (!Serial && millis() - tc < 300) delay(10);
    chargeMode();
  }
#else
  (void)resetReason; (void)serialStarted;
#endif
  float vBoot = readBattery();                           // mesure LED éteintes (tension au repos)
  battUpdate(vBoot, false);                              // V45 : niveau annoncé aux autres balles et au téléphone
  ledsPower(true);
uint32_t tBattShow = 0;
#if BATT_SHOW_MS > 0
  if (vBoot > 2.0f) {                                    // couleur = niveau de batterie : rouge (vide) -> vert (pleine)
    float pct = batteryPercent(vBoot);
    float r, g, b;
    hsvToRgb(120.0f * pct / 100.0f, r, g, b);
    for (int i = 0; i < NUM_LEDS; i++) strip.setPixelColor(i, (uint8_t)(r * 255), (uint8_t)(g * 255), (uint8_t)(b * 255));
    stripShow();
    tBattShow = millis() | 1u;                           // la couleur de batterie reste pendant l'initialisation (balle immobile)
  }
#endif

  if (!serialStarted) Serial.begin(115200);
  uint32_t t0 = millis();
  if (usbPowered()) { while (!Serial && millis() - t0 < 800) delay(10); }   // sans câble USB, pas de moniteur série à attendre
  if (Serial) {
    Serial.println();
    Serial.println("===== BALLE GRAVITE =====");
  }
  syncBegin();                                           // Bluetooth : la balle reprend le réglage des autres balles allumées

  imuOk = imuInit();
  if (imuOk) calibrateGyro();

#if BUILD_MODE == 2
  if (imuOk) runCalibration();
#endif

  buildGeometry();
  if (imuOk) initUpFromAccel();

  if (Serial) {
    Serial.print("Batterie au demarrage : "); Serial.print(vBoot, 3); Serial.print(" V (~");
    Serial.print((int)batteryPercent(vBoot)); Serial.println(" %)");
    Serial.print("BUILD_MODE = "); Serial.println(BUILD_MODE);
  }
#if BATT_SHOW_MS > 0
  if (tBattShow) { while (millis() - tBattShow < (uint32_t)BATT_SHOW_MS) delay(5); }   // au moins BATT_SHOW_MS d'affichage de la batterie
#endif
  // pas d'extinction ici : la première animation s'affiche directement à la suite (aucun flash intermédiaire)
}

void loop() {
  handleButton();
  syncPoll();
  gestureTick();
#if BUILD_MODE == 1
  loopWalk();
#else
  loopGravity();
#endif
}
