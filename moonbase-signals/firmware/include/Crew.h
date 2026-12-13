#pragma once
#include "MoonGame.h"

namespace moon {

enum class Cue : uint8_t { Any, Hungry, Tired, Bored, Grown, Field, Station, Shared, Local, Finale, Trusted };

struct Visit {
  uint8_t guest; // Pip or Moonbot
  Cue when;
  const char* title;
  const char* arrival;
  const char* sprout;
  const char* question;
  const char* replies[2];
  const char* responses[2];
  const char* memories[2];
};

inline const Visit& scene(unsigned i) {
  static const Visit visits[SocialCount]={
    {0,Cue::Any,"Two helmets",
     "Pip has brought a helmet with six holes.","Sprout: My ears only need two of those.",
     "Pip: It's the spare. Want to try it?",
     {"Try it on","Fix it for Pip"},
     {"Pip: You look like a very brave colander.","Pip: Thanks. That one always whistled."},
     {"I still laugh about the six-hole helmet.","My helmet fits better since you fixed it."}},
    {1,Cue::Any,"Name that rock",
     "Moonbot sets a little rock on the step.","Sprout: It looks like it wants a name.",
     "Moonbot: Should I put that in the log?",
     {"Name it Bean","Log it as a sample"},
     {"Moonbot: Bean, first of its sediment.","Moonbot: Sample L-12. Nickname pending."},
     {"Bean is still guarding the habitat steps.","I found a second rock for our sample log."}},
    {0,Cue::Hungry,"Lunch at the airlock",
     "Pip arrives with two pieces of starfruit.","Sprout: Even the skin smells good.",
     "Pip: Shall I split them or save one?",
     {"Split the fruit","Save one for later"},
     {"Pip: Three slices. I cut the big one badly.","Pip: I'll put your slice in the cold box."},
     {"I sharpened the knife after our fruit lunch.","There's a labeled shelf for your snacks now."}},
    {1,Cue::Tired,"A quieter room",
     "Moonbot dims its display as it comes in.","Sprout: Your lights feel softer today.",
     "Moonbot: Quiet music, or just the hum?",
     {"Play quiet music","Listen to the hum"},
     {"Moonbot: One song. No surprise trumpets.","Moonbot: I'll turn my fan down one notch."},
     {"I found another song without trumpets.","I kept the lower fan setting for you."}},
    {0,Cue::Bored,"The shadow contest",
     "Pip balances a glove on a flashlight.","Sprout: That shadow looks like a dragon.",
     "Pip: Can we make it move?",
     {"Give it wings","Give it two heads"},
     {"Pip: That's my sleeve. It works, though.","Pip: Two heads, one very confused glove."},
     {"I brought a paper wing for shadow dragons.","I can make three shadow heads now."}},
    {1,Cue::Grown,"New marks",
     "Moonbot has taped a ruler to the hatch.","Sprout: I can reach the top mark now.",
     "Moonbot: What shall the label say?",
     {"Sprout, grown up","Still Sprout"},
     {"Moonbot: New height saved. Nice work.","Moonbot: Same friend. Longer legs."},
     {"Your tall mark is still on the hatch.","The tape on your height mark says Sprout."}},
    {0,Cue::Field,"Across the dust",
     "Pip shakes dust out of a rover boot.","Sprout: Our trail still shows on the ridge.",
     "Pip: Should we leave markers for others?",
     {"Stack a cairn","Draw a map"},
     {"Pip: Three stones. That'll do.","Pip: Mark the slope that nearly fooled us."},
     {"The cairn we stacked is still standing.","The rover crew borrowed your ridge map."}},
    {1,Cue::Station,"After the lights",
     "Moonbot rolls in with a spare cable.","Sprout: The station lights stayed on!",
     "Moonbot: Where should this spare live?",
     {"Leave it at base","Put it on the rover"},
     {"Moonbot: I'll label the drawer this time.","Moonbot: Good. Repairs travel with us."},
     {"Your spare cable is in the top drawer.","I checked the rover. Your cable is aboard."}},
    {1,Cue::Shared,"A reply from far away",
     "Moonbot catches a burst of clear radio.","Sprout: Is that about what we sent?",
     "Moonbot: Yes. How should we reply?",
     {"Ask what they found","Invite a visit"},
     {"Moonbot: Asking for their field notes.","Moonbot: I included the airlock address."},
     {"Their field notes arrived in pieces.","No visitors yet. The porch light is on."}},
    {0,Cue::Local,"On our windowsill",
     "Pip clears room where the sun comes in.","Sprout: We kept something here for us.",
     "Pip: Should visitors be able to see it?",
     {"Put it on display","Keep it by our seats"},
     {"Pip: I'll put a little card beside it.","Pip: That's a good place for quiet things."},
     {"The label you picked still catches eyes.","Your discovery is still by our seats."}},
    {1,Cue::Finale,"The beacon after dark",
     "Moonbot comes back from the North Beacon.","Sprout: Is it still doing what we asked?",
     "Moonbot: Yes. Want a log or a live listen?",
     {"Write a log","Listen together"},
     {"Moonbot: I'll record what we changed.","Moonbot: First signal coming through now."},
     {"Your beacon log is in the crew locker.","I kept the beacon frequency on my dial."}},
    {0,Cue::Trusted,"A place for a friend",
     "Pip puts down a third cup by the hatch.","Sprout: That's the one with the chip.",
     "Pip: It's mine. Mind if I leave it here?",
     {"Leave it here","Pick a new cup"},
     {"Pip: Now I've got a reason to come back.","Pip: Okay, but keep the chipped one too."},
     {"Thanks for keeping a spot for my cup.","I still use the cup we picked together."}},
    {0,Cue::Any,"Dust in the vents",
     "Pip sneezes and a puff leaves the filter.","Sprout: It looked like a tiny cloud.",
     "Pip: Should I tell the weather office?",
     {"Call it a dust storm","Clean the filter"},
     {"Pip: Storm warning for one square foot.","Pip: I found my missing button in there."},
     {"The miniature weather report is framed.","I sewed the button back on that evening."}},
    {1,Cue::Trusted,"Good company",
     "Moonbot waits while Sprout watches Earth.","Sprout: You're unusually quiet tonight.",
     "Moonbot: Does it help if I stay?",
     {"Stay a little","Tell us a story"},
     {"Moonbot: I'll stay until the light moves.","Moonbot: I know how the dome got its name."},
     {"I'll sit with you again if you ask.","I found another story in the old logs."}},
    {0,Cue::Field,"The wrong boot",
     "Pip takes two left boots out of a bag.","Sprout: That explains your strange tracks.",
     "Pip: Trade boots or hop back?",
     {"Trade a boot","Race home hopping"},
     {"Pip: Now I've got one of each. Luxury.","Pip: Fine, but count from three slowly."},
     {"I check both boots before every survey.","I'd like a rematch on flatter dust."}},
    {1,Cue::Station,"One stubborn latch",
     "Moonbot has an airlock latch in its claw.","Sprout: It clicks the wrong way round.",
     "Moonbot: Change the latch or the arrows?",
     {"Turn the latch","Paint new arrows"},
     {"Moonbot: Now the inside crew can open it.","Moonbot: The painter requests a snack."},
     {"That latch still clicks the right way.","Your arrows still point the way out."}},
    {1,Cue::Any,"Life of a battery",
     "Moonbot arrives with its light blinking.","Sprout: Are you coming down with a cold?",
     "Moonbot: Low charge. Where should I dock?",
     {"Join us inside","Try the solar bench"},
     {"Moonbot: Indoor charge. Excellent tea.","Moonbot: Sun angle good. Seat chilly."},
     {"I like the outlet by your kitchen.","I put a cushion on the solar bench."}},
    {0,Cue::Any,"A packet from Earth",
     "Pip unfolds a photo of a blue ocean.","Sprout: It looks like the whole sky fell.",
     "Pip: Where should we hang it?",
     {"Over the table","Beside the hatch"},
     {"Pip: It'll look like a window at lunch.","Pip: Now we can wave at it on the way out."},
     {"I still look at the ocean photo at lunch.","Your ocean photo is the first thing I see."}},
    {0,Cue::Hungry,"Glowberry test",
     "Pip rolls a glowberry across the table.","Sprout: That one looks extra sour.",
     "Pip: Eat it now or put it in a pie?",
     {"Taste it now","Make a pie later"},
     {"Pip: Wow. My eyes are watering.","Pip: Good call. We can add something sweet."},
     {"I brought sweeter berries this time.","The berry pie needed only a little sugar."}},
    {1,Cue::Tired,"One last check",
     "Moonbot checks the lock and dims a lamp.","Sprout: Is it safe to curl up now?",
     "Moonbot: Yes. I can keep watch.",
     {"Keep one light on","Turn the lights off"},
     {"Moonbot: One lamp. I'll sit by it.","Moonbot: I'm here if you need anything."},
     {"I know which little lamp you like on.","I can do another quiet lights-out watch."}},
    {1,Cue::Bored,"Secret signal",
     "Moonbot flashes its light twice.","Sprout: Wait, does that mean something?",
     "Moonbot: It can. Pick our crew signal.",
     {"Two quick flashes","One long flash"},
     {"Moonbot: Twice means come look.","Moonbot: One long flash means I'm here."},
     {"Two flashes, remember? Come look.","One long flash today. I'm here."}},
    {0,Cue::Grown,"A longer jump",
     "Pip chalks two lines by the greenhouse.","Sprout: My feet used to stop at that one.",
     "Pip: Mark a new jump or try together?",
     {"Mark a new jump","Jump side by side"},
     {"Pip: Your old line can stay.","Pip: We landed almost at the same time."},
     {"Both your jump marks are still there.","We make a good pair of jumpers."}},
    {0,Cue::Finale,"Before heading home",
     "Pip stops to watch the beacon blink.","Sprout: It looks smaller from our steps.",
     "Pip: Want to wave or just sit together?",
     {"Wave to the beacon","Sit a little longer"},
     {"Pip: It blinked. I'm calling that a wave.","Pip: We'll head inside when you're ready."},
     {"I'll wave at the beacon with you again.","I kept our spot on the steps clear."}},
    {1,Cue::Any,"Something in the mail",
     "Moonbot arrives holding a dented tin.","Sprout: It sounds like seeds inside.",
     "Moonbot: Shall we open it or ask first?",
     {"Open it together","Find its sender"},
     {"Moonbot: They are cookies. Tiny ones.","Moonbot: The baker says they're for us."},
     {"I found another tin of those cookies.","I sent the baker a thank-you note."}},
  };
  return visits[i];
}

inline bool eligible(const Visit& visit,const Progress& p) {
  switch(visit.when) {
    case Cue::Any: return true;
    case Cue::Hungry: return p.charge<=58;
    case Cue::Tired: return p.rest<=62;
    case Cue::Bored: return p.spark<=65;
    case Cue::Grown: return p.grown();
    case Cue::Field: return p.route==1 && p.cleared(Mission::Survey);
    case Cue::Station: return p.route==2 && p.cleared(Mission::Circuit);
    case Cue::Shared: return (p.resolution?p.resolution:p.carry)==1;
    case Cue::Local: return (p.resolution?p.resolution:p.carry)==2;
    case Cue::Finale: return p.stamps & (1u<<(ArchiveSlots-1));
    case Cue::Trusted: return p.bond[visit.guest]>=3;
  }
  return false;
}

inline const char* visitorName(uint8_t guest) { return guest==0?"Pip":"Moonbot"; }
inline const char* bondName(uint8_t count) {
  return count>=6?"Close friend":count>=3?"Friend":count?"Crew mate":"New face";
}

}
