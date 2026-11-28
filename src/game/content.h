#pragma once
// Game content compiled into the server, so there are no files to lose or
// fail to parse on game night.

#include <vector>

namespace feast {

struct WordPair {
  const char* mainWord;
  const char* impostorWord;
};

const std::vector<WordPair>& wordPairs();

struct WyrPrompt {
  const char* optionA;
  const char* optionB;
};

const std::vector<WyrPrompt>& wyrPrompts();

// Around the Table: a question about the subject with four options, A to D.
struct AttQuestion {
  const char* question;
  const char* options[4];
};

const std::vector<AttQuestion>& attQuestions();

// Around the Table, open-ended ("The Group Knows You"): no options.
const std::vector<const char*>& attOpenQuestions();

}  // namespace feast
