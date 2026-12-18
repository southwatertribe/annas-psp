/* things.c: every lost thing in the game, in one table.
   To add one: add its LOST_ id in ug.h, a row here, and a drawing in tools/make_assets.py (same order),
   then run  python3 tools/make_assets.py.  Every lost thing must have a drawing and a description:
   they show on the shelf card in the flat. */
#include "ug.h"

const Thing things[LOST_COUNT] = {
    [LOST_WHISTLE] = { "Lupe's whistle", "Lupe's whistle", "Lupe Ortega, 3B", "The Cellar",
        "Brass, dented, on a cord braided from three old show leads. Every dog in the block comes running when she blows it. "
        "So, it turns out, do the rats.", LAYER_CELLAR },
    [LOST_PHOTO] = { "A photograph", "an old photograph", "Lupe Ortega, 3B", "The Cellar",
        "Lupe and a woman in sunglasses on a beach. On the back: \"Vallarta, '91. Forever.\" Someone has drawn a small "
        "moustache on the woman. It wasn't the rats.", LAYER_CELLAR },
    [LOST_RIBBON] = { "Champion ribbon", "a champion ribbon", "Lupe Ortega, 3B", "The Cellar",
        "Best in Show, Guadalajara, 1979. Lupe's first champion, a Xolo called Reina. The blue has faded to the colour of "
        "a winter sky. Lupe pinned it on Toffee's scarf: one more bone of health.", LAYER_CELLAR },
    [LOST_STUDBOOK] = { "Stud book", "Lupe's stud book", "Lupe Ortega, 3B", "The Cellar",
        "Thirty years of bloodlines in blue ballpoint: every litter, every name, every champion. "
        "Not a single dachshund in it. Yet.", LAYER_CELLAR },
    [LOST_LIGHTER] = { "Greg's lighter", "Greg's lighter", "Greg, 1A", "The Old Pipes",
        "A brass petrol lighter, engraved: \"To Greg, from the boiler crew, 1987.\" A present for his first night on the boilers. "
        "It has lit roughly forty thousand cigarettes and never once failed.", LAYER_PIPES },
    [LOST_THERMOS] = { "Greg's thermos", "Greg's thermos", "Greg, 1A", "The Old Pipes",
        "Green enamel, dented on every side, with a cup that is also the lid. Somehow still warm. "
        "The tea inside is very sweet and very strong, and not, Greg insists, his.", LAYER_PIPES },
    [LOST_LOGBOOK] = { "Boiler logbook", "the boiler logbook", "Greg, 1A", "The Old Pipes",
        "Thirty-nine years of pressures and temperatures in neat pencil. The last few pages are rat drawings of a large man "
        "asleep in a chair, captioned \"ZZZ\". They are, Greg admits, quite good.", LAYER_PIPES },
    [LOST_GLASSES] = { "Reading glasses", "Greg's glasses", "Greg, 1A", "The Old Pipes",
        "Thick lenses, one arm mended with electrical tape. Without them Greg can read the pressure gauge, roughly, "
        "and nothing else. He once mistook Toffee for a long cat.", LAYER_PIPES },
    [LOST_TICKET] = { "Lottery ticket", "a lottery ticket", "Greg, 1A", "The Old Pipes",
        "Sportloto, six numbers out of forty-nine, every one of them circled twice. A winner. "
        "Greg gave all of it to the animal shelter on Lenina Street. And bought a truck. A nice one.", LAYER_PIPES },
    [LOST_GREENCARD] = { "A green card", "somebody's green card", "Mercedes Luna, 5C", "The Metro",
        "A client's. Mercedes lost it the night before the hearing and has not slept since. The photograph is a young woman "
        "with brown hair and bangs. The name on it is ANNA. Toffee knows that smell.", LAYER_METRO },
    [LOST_NOTARY] = { "Notary stamp", "a notary stamp", "Mercedes Luna, 5C", "The Metro",
        "A wooden handle worn smooth by ten thousand thumps. It says CERTIFIED TRUE COPY in a neat blue oval. "
        "The rats were using it on their Committee notices. None of those were true.", LAYER_METRO },
    [LOST_PEN] = { "Lucky pen", "Mercedes' lucky pen", "Mercedes Luna, 5C", "The Metro",
        "A blue fountain pen with a gold band. Every case it has signed has been won. Mercedes says that is not "
        "superstition, it is a statistic. She bought it with her first fee.", LAYER_METRO },
    [LOST_HEEL] = { "Broken heel", "a broken heel", "Mercedes Luna, 5C", "The Metro",
        "Red, four inches, snapped clean off in a metro grating at one in the morning. Mercedes walked the rest of the "
        "tunnel on one heel and did not slow down. She kept the shoe.", LAYER_METRO },
    [LOST_POSTCARD] = { "A postcard", "a postcard", "Mercedes Luna, 5C", "The Metro",
        "A city of pink stone and arches under a mountain with two snowy peaks. On the back, in careful handwriting: "
        "\"So you can see where I'm from. Thank you for everything.\" Mercedes keeps it over her desk.", LAYER_METRO },
    [LOST_BRACELET] = { "Friendship bracelet", "a friendship bracelet", "Sammy, 4D", "Frozen Spring",
        "Red, teal and yellow thread, braided tight, with half a heart on a little bead. Sammy made two of them on a "
        "long bus ride. The other half is on the wrist of the bravest person she knows.", LAYER_ICE },
    [LOST_EARBUD] = { "Left earbud", "Sammy's left earbud", "Sammy, 4D", "Frozen Spring",
        "One white earbud, still playing. Something with a lot of bass. Sammy has been skating to half of every song "
        "for weeks and says it has ruined her sense of left.", LAYER_ICE },
    [LOST_GUARDS] = { "Skate guards", "a pair of skate guards", "Sammy, 4D", "Frozen Spring",
        "Two pink rubber guards with a gold star sticker. They keep a blade sharp off the ice. The rats were using them "
        "as sled runners. They were very good sled runners.", LAYER_ICE },
    [LOST_MEDAL] = { "Silver medal", "a silver medal", "Sammy, 4D", "Frozen Spring",
        "Second place, regional juniors. She fell on the last jump, got up, and finished the programme. She keeps this "
        "one and has no idea where the gold ones are.", LAYER_ICE },
    [LOST_SCRUNCHIE] = { "Lucky scrunchie", "Sammy's lucky scrunchie", "Sammy, 4D", "Frozen Spring",
        "Purple velvet, a bit stretched. Every jump Sammy has ever landed, she landed in this. There are still a few "
        "hairs in it. Toffee thinks it smells of rink and oranges.", LAYER_ICE },
    [LOST_CHAPMAN] = { "Chapman cigarettes", "a pack of Chapmans", "Anna", "Deep Garden",
        "Chocolate flavour. Brown paper, gold band, and almost impossible to find. Anna has been making this pack last "
        "for months: one at a time, on good days only. There are four left. Toffee counted twice.", LAYER_GARDEN },
    [LOST_DUCK] = { "Rubber duck", "a rubber duck", "Anna", "Deep Garden",
        "Yellow, a little faded, with a very serious expression. It rides on the dashboard of Anna's Jeep and supervises the traffic. "
        "It still squeaks. The rats are afraid of it, and nobody knows why.", LAYER_GARDEN },
    [LOST_ELOREA] = { "Elorea \"Water\"", "a bottle of perfume", "Anna", "Deep Garden",
        "Frosted glass, a heavy black wooden cap. It smells like clean sheets, cold lemon and a window left open. "
        "Anna wears it on days she wants to feel brand new. Toffee sneezed twice.", LAYER_GARDEN },
    [LOST_MIYAGI] = { "Miyagi, \"Old Days\"", "a Miyagi record", "Anna", "Deep Garden",
        "A black record in a plain card sleeve, typewriter letters on a white label. The corners are soft from being "
        "pulled out and put back. She plays it loud, with the window open.", LAYER_GARDEN },
};
