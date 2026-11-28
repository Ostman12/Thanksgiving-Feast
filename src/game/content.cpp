#include "game/content.h"

namespace feast {

// Each pair is close enough that the impostor can bluff, different enough that
// a careful clue gives them away.
const std::vector<WordPair>& wordPairs() {
  static const std::vector<WordPair> pairs = {
      {"Turkey", "Chicken"},
      {"Pumpkin Pie", "Apple Pie"},
      {"Cranberry Sauce", "Gravy"},
      {"Stuffing", "Mashed Potatoes"},
      {"Pilgrim", "Cowboy"},
      {"Football", "Basketball"},
      {"Parade", "Concert"},
      {"Cornucopia", "Fruit Basket"},
      {"Sweet Potato", "Carrot"},
      {"Leftovers", "Takeout"},
      {"Thanksgiving", "Christmas"},
      {"Wishbone", "Drumstick"},
      {"Nap", "Bedtime"},
      {"Oven", "Microwave"},
      {"Corn", "Peas"},
      {"Grandma", "Aunt"},
      {"Black Friday", "Cyber Monday"},
      {"Autumn Leaves", "Snowflakes"},
      {"Scarecrow", "Snowman"},
      {"Apple Cider", "Hot Chocolate"},
      {"Dinner Rolls", "Cornbread"},
      {"Casserole", "Lasagna"},
      {"Tablecloth", "Napkin"},
      {"Fireplace", "Candle"},
      {"Road Trip", "Flight"},
      {"Pecan Pie", "Cheesecake"},
      {"Whipped Cream", "Ice Cream"},
      {"Family Photo", "Selfie"},
      {"Harvest", "Picnic"},
      {"Kids Table", "High Chair"},
  };
  return pairs;
}

// Both options should hurt a little, so the room actually splits.
const std::vector<WyrPrompt>& wyrPrompts() {
  static const std::vector<WyrPrompt> prompts = {
      {"Eat only cranberry sauce for a year", "Never eat pie again"},
      {"Host Thanksgiving for 30 relatives", "Spend Thanksgiving alone at an airport"},
      {"Carve the turkey on live TV", "Do the dishes for the whole street"},
      {"Have gravy instead of water forever", "Have no gravy ever again"},
      {"Sit at the kids table until you're 40", "Give a speech before every meal"},
      {"Eat a whole raw onion", "Drink a cup of turkey grease"},
      {"Lose the remote during the big game", "Have the oven die mid-turkey"},
      {"Only eat leftovers for a month", "Never have leftovers again"},
      {"Tell everyone your salary", "Let Grandma read your texts"},
      {"Wear a turkey costume to work for a week", "Wear a pilgrim hat every day for a year"},
      {"Black Friday shopping at 3 a.m.", "Wrap 100 presents with no tape"},
      {"Eat stuffing out of the bird", "Eat sweet potatoes with marshmallows for every meal"},
      {"Have every dinner end in a political debate", "Have every dinner in total silence"},
      {"Cook the whole feast alone", "Clean up the whole feast alone"},
      {"Fall asleep at the table", "Spill gravy on the host"},
      {"Give up mashed potatoes forever", "Give up dinner rolls forever"},
      {"Let your phone post your thoughts all dinner", "Let your family pick your outfit"},
      {"Eat a turkey drumstick in one bite", "Eat a whole pie with no hands"},
      {"Drive 12 hours to dinner", "Fly with three connecting flights"},
      {"Have a dog eat the turkey", "Have the turkey still frozen at noon"},
  };
  return prompts;
}


// Around the Table: generated from docs/around-the-table-questions.md (keep in sync).
const std::vector<AttQuestion>& attQuestions() {
  static const std::vector<AttQuestion> questions = {
      {"What's your ideal way to spend a completely free afternoon?",
       {"Out doing something active", "On the couch with a show or game", "Hanging out with friends", "Working on a hobby or project"}},
      {"What's a small purchase that instantly improves your day?",
       {"A good coffee or drink", "A snack or treat", "Something for a hobby", "A new game, book, or song"}},
      {"What role do you naturally take when planning a group trip?",
       {"The planner with the spreadsheet", "The one who finds the food spots", "\"I'm down for whatever\"", "The one who forgets to pack something"}},
      {"Routine or variety?",
       {"Same routine every day", "Mostly routine, small surprises", "Mostly new things, a few habits", "Something different every single day"}},
      {"What's your preferred way to spend a Friday night?",
       {"Going out", "Staying in and recharging", "A small hangout at someone's place", "Gaming or a movie marathon"}},
      {"What's one thing you always make time for, no matter how busy?",
       {"Working out", "A real meal", "Talking to friends or family", "Gaming, shows, or a hobby"}},
      {"What would you rather have more of?",
       {"Free time", "Travel", "Money", "Sleep"}},
      {"What do you procrastinate on the most?",
       {"Chores", "Replying to messages", "Appointments and errands", "Work or school deadlines"}},
      {"You get $500, but you have to spend it within 24 hours. What do you do?",
       {"Treat everyone to a big dinner", "Something for my hobby", "Clothes or shoes", "A spontaneous day trip"}},
      {"Your group gets lost in an unfamiliar city. What's your first move?",
       {"Maps app, immediately", "Ask a local", "Keep walking, it's an adventure", "Find food first, figure it out later"}},
      {"You can instantly master one skill overnight. What are you choosing?",
       {"A new language", "An instrument", "Cooking like a chef", "A sport"}},
      {"You're planning a surprise day out for everyone. What's the plan?",
       {"Theme park or arcade", "Hike or beach day", "Food tour around town", "Escape room, then game night"}},
      {"You get a free plane ticket to anywhere in the world. Where are you going?",
       {"Japan", "Europe", "A tropical beach", "Somewhere nobody here has heard of"}},
      {"You have to compete against your friends. What kind of competition do you pick?",
       {"Video games", "A sport", "Trivia", "Cooking or baking"}},
      {"You can relive one day from your life. Which kind?",
       {"A big special occasion", "An ordinary happy day", "A day on a trip", "A day from childhood"}},
      {"You get a whole month with no school or work. How do you spend it?",
       {"Travel as far as possible", "Learn something new", "Rest and do nothing", "Time with friends and family"}},
      {"What was your favorite thing to do as a kid?",
       {"Video games", "Playing outside or sports", "Drawing, building, or crafts", "Reading or watching shows"}},
      {"What was your favorite subject in school?",
       {"Math or science", "English or history", "Art or music", "Gym (or lunch)"}},
      {"What was your dream job when you were younger?",
       {"Pro athlete", "Doctor, vet, or scientist", "Artist, musician, or actor", "Something wild (astronaut, dinosaur…)"}},
      {"What were you surprisingly good at growing up?",
       {"A sport", "An instrument or art", "School", "Video games"}},
      {"What kind of music did you listen to when you were younger?",
       {"Pop", "Hip-hop or R&B", "Rock or alternative", "Whatever was on in the car"}},
      {"What's a food combination you swear by?",
       {"Fries dipped in a milkshake", "Pizza with ranch", "Rice with almost anything", "Sweet and salty snacks mixed together"}},
      {"Which household chore do you actually enjoy?",
       {"Cooking", "Laundry", "Dishes", "None of them, ever"}},
      {"Which very specific thing annoys you the most?",
       {"Slow walkers", "Loud chewing", "People who are always late", "Bad Wi-Fi"}},
      {"Which Thanksgiving plate are you making first?",
       {"Turkey and gravy", "Mashed potatoes and stuffing", "Mac and cheese", "Straight to dessert"}},
      {"Someone suggests a spontaneous road trip, right now. You:",
       {"Already in the car", "In, if we're back tonight", "Need a day to plan", "Hard pass"}},
      {"If the group started a business together, what role would you take?",
       {"The boss", "The ideas person", "The money person", "The one doing the actual work"}},
      {"How long could you go without your phone?",
       {"An hour, tops", "A day", "A few days", "A week, easily"}},
      {"What type of vacation would you suggest for the group?",
       {"Beach", "Big city", "Camping or outdoors", "Theme park"}},
      {"Cooking competition with the group. What are you making?",
       {"Something fancy", "Comfort food", "A dessert", "Takeout, plated like I made it"}},
      {"How would you most likely become famous by accident?",
       {"A viral video", "A wild talent show moment", "Saving someone's day", "Becoming a meme"}},
      {"You have to teach the whole group something. What is it?",
       {"A game", "A recipe", "A sport or workout", "A random topic I'm obsessed with"}},
      {"What did you (or would you) spend your first paycheck on?",
       {"Food", "Clothes or shoes", "Tech or games", "Saved it"}},
      {"You pick the restaurant for a group dinner. What kind?",
       {"Mexican", "Sushi, ramen, or Korean BBQ", "Pizza or Italian", "Burgers or BBQ"}},
      {"You plan the perfect group hangout. What is it?",
       {"Game night at someone's place", "A night out", "An outdoor adventure", "A road trip"}},
  };
  return questions;
}

// Around the Table, open-ended: generated from docs/around-the-table-questions.md.
const std::vector<const char*>& attOpenQuestions() {
  static const std::vector<const char*> questions = {
      "What's your ideal way to spend a completely free afternoon?",
      "What's something you could talk about for hours without getting bored?",
      "What's one thing you always make time for, no matter how busy you are?",
      "What kind of place makes you feel most comfortable?",
      "What's something you always put off doing?",
      "You get $500 that you have to spend in 24 hours. What do you buy?",
      "You can master one skill overnight. Which one?",
      "You can live in another country for a year. Where do you go?",
      "You can invite any three people, living or historical, to dinner. Who?",
      "You get a free plane ticket anywhere in the world. Where are you going?",
      "What was your favorite thing to do as a kid?",
      "What food immediately reminds you of home?",
      "What's a hobby you used to have but haven't touched in years?",
      "What was your dream job when you were younger?",
      "Which fictional character did you look up to as a kid?",
      "What's a place from your childhood you'd love to visit again?",
      "What's a popular movie or game you don't get the hype about?",
      "What's an oddly specific thing that annoys you?",
      "If the group started a business together, what would you do in it?",
      "You could spend a whole day doing anything. What would you do?",
  };
  return questions;
}

}  // namespace feast
