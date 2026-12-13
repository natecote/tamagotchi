#pragma once
#include "MoonGame.h"

namespace moon {

struct Crossroads {
  const char* trail;
  const char* station;
  const char* firstChoice;
  const char* secondChoice;
  const char* entries[4];
  const char* consequences[4];
};

inline const Crossroads& crossroads(unsigned site) {
  static const Crossroads scenes[ArchiveSlots] = {
    {"Follow a trail of rolling seed pods","Power the dome's old radio",
     "Send a seed sample","Plant it in the dome",
     {"Traveling seed","Moonseed grove","Botanist's reply","Nursery lights"},
     {"A distant gardener answers.","A new leaf curls toward the stars.","The radio calls the seeds by name.","Baby plants grow under amber lamps."}},
    {"Follow the hum over the ridge","Repair the buried listening post",
     "Share the recording","Keep the crystals quiet",
     {"Ridge melody","Silent crystal","Listener's map","Echo chamber"},
     {"Three stations answer in harmony.","Sprout hears the hum without a mic.","A listener marks a hidden canyon.","You leave a dark room full of echoes."}},
    {"Track the brighter of two echoes","Reconnect the mirror dish",
     "Send the echo outward","Turn the mirror inward",
     {"Sky reflection","Pocket mirror","Twin pings","Mirror gallery"},
     {"A relay sends back a different sky.","Sprout makes a star on the wall.","Another dish confirms both echoes.","The wall lights up with old calls."}},
    {"Look for footprints by the relay","Bring the station lights back",
     "Answer the distress call","Leave a light on",
     {"Courier trail","Lantern path","Rescue receipt","Night shelter"},
     {"A late courier finally checks in.","The lights mark a way over rocks.","The relay logs its first safe return.","A traveler leaves a thank-you note."}},
    {"Map the chamber through the hatch","Power the vault's second door",
     "Send out a copy","Keep the original here",
     {"Published star map","Vault mural","Doorway chart","Sealed blueprint"},
     {"Other crews find the lost landing.","Sprout traces the stars by hand.","A second vault compares its chart.","The local room becomes a museum."}},
    {"Follow six-toed prints in the dust","Repair the crater's motion camera",
     "Invite the visitor over","Give the visitor space",
     {"Visitor's reply","Clear footprint","Camera portrait","Quiet crossing"},
     {"A shy creature chirps back.","The trail stays clear and quiet.","The camera catches a little wave.","You leave the route open at night."}},
    {"Track the flowers' magnet trail","Restore the garden sensor",
     "Share the bloom data","Build a quiet garden",
     {"Magnetic atlas","Compass sprouts","Storm forecast","Garden record"},
     {"Crews can avoid tomorrow's storm.","New buds turn as you walk past.","The garden radios a storm warning.","The restored sensor protects the beds."}},
    {"Scout the rocks below the bridge","Restore the bridge lanterns",
     "Signal the crossing","Keep a way station",
     {"Ravine shortcut","Canyon lantern","Crossing broadcast","Rest-stop lamp"},
     {"Travelers adopt the new route.","A warm light marks a safe ledge.","Bridge crossings resume by radio.","A small shelter opens to hikers."}},
    {"Follow the lights into shadow","Repair the dawn mirror controls",
     "Relay the beacon code","Keep dawn for the base",
     {"Shadow message","Sunrise lens","Handoff signal","Dawn beacon"},
     {"The next relay forwards the code.","The lens warms the observation deck.","A far station takes the next shift.","The base lights up at first sun."}},
    {"Explore the trail beyond the hatch","Restore power to the cargo lift",
     "Send the cargo onward","Save supplies for base",
     {"Delivery address","Emergency crate","Cargo manifest","Workshop stock"},
     {"The intended crew gets its parcel.","You leave a kit for the next rover.","The lift sends a long-lost delivery.","Moonbot finds parts for old tools."}},
    {"Find where the notes get louder","Repair the mesa's tuning array",
     "Broadcast the tune","Record it for the crew",
     {"Mesa broadcast","Private chime","Tuned relay","Listening bench"},
     {"A distant listener knows the tune.","Sprout learns its first three notes.","The static fades into a clear reply.","The crew installs a quiet spot."}},
    {"Track the direction of the dish","Repair the dish's transmitter",
     "Ask for an answer","Listen for old messages",
     {"Mail route","Old postcards","Live contact","Recovered voices"},
     {"A courier sends you a rendezvous.","Forgotten messages play again.","The network puts you through live.","You hear the base's first crew."}},
    {"Find the cave's other entrance","Trace the cavern's power cables",
     "Share a tunnel map","Save a refuge for base",
     {"Cavern map","Quiet grotto","Listening network","Shelter circuit"},
     {"The next survey crew has a guide.","Sprout finds a safe place to nap.","Three quiet posts come back online.","The cave stays warm through night."}},
    {"Follow tracks to the summit","Restore power to the North Beacon",
     "Open a public channel","Make it a local refuge",
     {"Open sky ending","Hidden refuge ending","Network ending","Lighthouse ending"},
     {"Distant crews join an open channel.","The moon gets a quiet refuge.","The restored network links the bases.","The beacon guides travelers home."}},
  };
  return scenes[site % ArchiveSlots];
}

}
