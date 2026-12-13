#pragma once
#include "MoonGame.h"

namespace moon {

struct Expedition {
  const char* site;
  const char* briefing;
  const char* lead;
  const char* relic;
  const char* record;
};
inline const Expedition& expedition(unsigned id) {
  static const Expedition days[ArchiveSlots] = {
    {"Greenhouse Dome", "A pulse woke the greenhouse.", "Find the source before dusk.", "Moonseed capsule", "It carried seeds from six worlds."},
    {"Crystal Ridge", "The ridge is singing in code.", "Record it before the rocks cool.", "Singing mica", "Its notes map a path underground."},
    {"Mare of Mirrors", "Our dishes caught a double echo.", "Which signal came from the moon?", "Mirror flake", "One side reflects radio waves."},
    {"Drift Station", "A dark relay sent a distress ping.", "Someone left the lights running.", "Relay key", "The station kept a visitor log."},
    {"Blue Vault", "A door has opened by itself.", "Map the chamber beyond it.", "Star-print tile", "Five stars mark a lost landing."},
    {"Kestrel Crater", "Something crossed our trail.", "Compare tracks and boot prints.", "Glass footprint", "The visitor walked on six toes."},
    {"Silent Garden", "The flowers all faced the ridge.", "Search for a signal in the soil.", "Compass bloom", "Its petals track magnetic storms."},
    {"Violet Ravine", "An old rope bridge is sparking.", "Restore the lights for travelers.", "Lantern wire", "Someone repaired it while waiting."},
    {"Terminator Pass", "Lights blink on the shadow line.", "Figure out who is sending them.", "Twilight lens", "It can read a signal at sunrise."},
    {"Pumice Flats", "A dry storm uncovered a hatch.", "Check the trail for lost cargo.", "Cargo seal", "The stamp matches the relay key."},
    {"Needle Mesa", "The mesa is repeating a word.", "Separate the message from echoes.", "Chime reed", "It spells a name in long notes."},
    {"Far Dish", "The dish turned away from Earth.", "Track the signal it was following.", "Dish bearing", "It points to the old mail route."},
    {"Hollow Peak", "Our scanner saw a room in rock.", "Trace its cables back to a door.", "Cavern spool", "The tunnels were a listening post."},
    {"North Beacon", "The relics all point here.", "Trace one final message home.", "Beacon core", "The network welcomes new crews."},
  };
  return days[id % ArchiveSlots];
}

struct Line { const char* who; const char* first; const char* second; };
inline const Line& chatter(unsigned index) {
  static const Line lines[] = {
    {"Sprout","I tried counting craters.","Then I fell into number six."},
    {"Pip","I brought two snacks.","They were both emergency snacks."},
    {"Moonbot","Classifying your rock.","Result: a very good rock."},
    {"Sprout","Is Earth always that blue?","No wonder the sky misses it."},
    {"Pip","The greenhouse has a ghost.","It waters plants suspiciously well."},
    {"Moonbot","I received a mystery signal.","It was Pip opening a snack."},
    {"Sprout","I found your footprint!","Now I have a matching pair."},
    {"Pip","Want a lunar fun fact?","Moon dust sticks to everything."},
    {"Moonbot","I made a list of anomalies.","You are on the fun one."},
    {"Sprout","We should name that rock.","It looks exactly like a Bean."},
    {"Pip","You're good at noticing stuff.","What did the trail miss today?"},
    {"Moonbot","I dream in dots and dashes.","Last night was mostly dots."},
    {"Sprout","My antenna tickles out here.","Think it can hear the stars?"},
    {"Pip","I left you a trail marker.","If it moves, that's my lunch."},
    {"Moonbot","The base is 99% dust-free.","The remaining 1% is legendary."},
    {"Sprout","I like the quiet here.","We can make our own noise."},
    {"Pip","The moon has no wind.","So who moved my hat?"},
    {"Moonbot","Today's forecast is rocks.","Tomorrow: more interesting rocks."},
    {"Sprout","Do you think crystals sleep?","That one looks pretty settled."},
    {"Pip","Find a lost postbox today?","Ask before you open it."},
    {"Moonbot","The stars are very punctual.","My snack alarm is even better."},
    {"Sprout","A big jump? I can do that.","Landing is the tricky bit."},
    {"Pip","Standing in a crater counts","as being down to Earth. Sort of."},
    {"Moonbot","Signal strength is excellent.","Friendship signal also excellent."},
    {"Sprout","Keep the strange rocks.","The ordinary ones have friends."},
    {"Pip","Let's check the ridge later.","The crystals hum when it's quiet."},
    {"Moonbot","There is no wrong question.","There are some very wrong wires."},
    {"Sprout","I can be brave and scared.","I checked. It works."},
    {"Pip","My notebook says page six.","Page six says check the notebook."},
    {"Moonbot","If the trail looks confusing,","return to the last safe spot."},
    {"Sprout","I picked you a moonflower.","It might have picked us, too."},
    {"Pip","We can rush or investigate.","I'd rather find the good clues."},
    {"Moonbot","Making mistakes is normal.","I once tried to charge a pebble."},
    {"Sprout","Our clubhouse has planets.","I mean windows. Same idea."},
    {"Pip","You keep the strange clue.","I'll keep the strange sandwich."},
    {"Moonbot","If we get lost, stop and look.","I have charged both flashlights."},
  };
  return lines[index % (sizeof(lines) / sizeof(lines[0]))];
}
}
