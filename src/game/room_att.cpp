// Room's Around the Table methods (rules.md Game 3). Scoring is pure
// functions in att.cpp; this file wires them to the room's state.
//
// A round: att_choose (subject picks a multiple-choice or an open-ended
// question) -> att_pick (everyone answers) -> att_judge (open-ended only: the
// subject marks the guesses) -> att_reveal.

#include <algorithm>

#include "game/content.h"
#include "game/room.h"
#include "game/text.h"

namespace feast {

namespace {
bool contains(const std::vector<std::string>& ids, const std::string& id) {
  return std::find(ids.begin(), ids.end(), id) != ids.end();
}

// An unused index into a list of `size`; starts over once all were used.
std::size_t pickUnused(std::size_t size, std::set<std::size_t>& used, std::mt19937& rng) {
  if (used.size() >= size) used.clear();
  std::vector<std::size_t> unused;
  for (std::size_t i = 0; i < size; ++i) {
    if (used.count(i) == 0) unused.push_back(i);
  }
  std::size_t index = unused[std::uniform_int_distribution<std::size_t>(0, unused.size() - 1)(rng)];
  used.insert(index);
  return index;
}
}  // namespace

// ---------------------------------------------------------------- setup

namespace {
int turnsTaken(const std::vector<std::string>& pastSubjects, const std::string& id) {
  return static_cast<int>(std::count(pastSubjects.begin(), pastSubjects.end(), id));
}
}  // namespace

// Someone with a turn left is connected right now.
bool Room::nextSubjectAvailable() const {
  for (const Player& p : players_) {
    if (p.connected && turnsTaken(pastSubjects_, p.id) < kAttTurnsPerPlayer) return true;
  }
  return false;
}

std::size_t Room::pickAttQuestion() {
  return pickUnused(attQuestions().size(), usedAttQuestions_, rng_);
}

std::size_t Room::pickAttOpenQuestion() {
  return pickUnused(attOpenQuestions().size(), usedAttOpen_, rng_);
}

// Steps 1-2: the subject, and their first pair of questions, shown to them
// only. rules.md: a random connected player among those with the fewest turns
// (so everyone's first turn comes before anyone's second), and not the
// previous subject unless nobody else is left. Returns false if nobody can be
// the subject.
bool Room::setupAttRound() {
  int fewest = kAttTurnsPerPlayer;
  for (const Player& p : players_) {
    if (p.connected) fewest = std::min(fewest, turnsTaken(pastSubjects_, p.id));
  }
  if (fewest >= kAttTurnsPerPlayer) return false;
  std::vector<std::string> candidates;
  for (const Player& p : players_) {
    if (p.connected && turnsTaken(pastSubjects_, p.id) == fewest) candidates.push_back(p.id);
  }
  if (candidates.size() > 1 && !pastSubjects_.empty()) {
    const std::string& previous = pastSubjects_.back();
    candidates.erase(std::remove(candidates.begin(), candidates.end(), previous), candidates.end());
  }

  att_ = AttRoundState{};
  att_.subjectId =
      candidates[std::uniform_int_distribution<std::size_t>(0, candidates.size() - 1)(rng_)];
  pastSubjects_.push_back(att_.subjectId);
  att_.questionIndex = pickAttQuestion();
  att_.openIndex = pickAttOpenQuestion();
  att_.skipsLeft = kAttSkipsPerTurn;

  emit(attSubjectEvent());
  emit(attPreview(), att_.subjectId);  // Private: skipped questions never reach others.
  return true;
}

AttSubjectEvent Room::attSubjectEvent() const {
  return AttSubjectEvent{att_.subjectId, round_, attTotalRounds_};
}

AttPreviewEvent Room::attPreview() const {
  const AttQuestion& q = attQuestions()[att_.questionIndex];
  return AttPreviewEvent{q.question,
                         {q.options[0], q.options[1], q.options[2], q.options[3]},
                         attOpenQuestions()[att_.openIndex],
                         att_.skipsLeft};
}

// ---------------------------------------------------------------- choosing

std::string Room::attSkip(const std::string& playerId, std::int64_t nowMs) {
  if (phase_ != Phase::AttChoose) return "wrong phase";
  if (playerId != att_.subjectId) return "not the subject";
  if (att_.skipsLeft <= 0) return "no skips left";

  --att_.skipsLeft;
  att_.questionIndex = pickAttQuestion();  // a whole new pair
  att_.openIndex = pickAttOpenQuestion();
  emit(attPreview(), att_.subjectId);
  enterPhase(Phase::AttChoose, nowMs);  // A fresh 20 s to read the new questions.
  return "";
}

std::string Room::attContinue(const std::string& playerId, bool open, std::int64_t nowMs) {
  if (phase_ != Phase::AttChoose) return "wrong phase";
  if (playerId != att_.subjectId) return "not the subject";
  att_.open = open;
  advance(nowMs);
  return "";
}

// Step 3 begins: the chosen question goes to everyone. (The deadline and the
// host's Next arrive here with att_.open still false: multiple choice.)
void Room::startAttPick(std::int64_t nowMs) {
  if (att_.open) {
    att_.question = AttQuestionEvent{att_.subjectId, attOpenQuestions()[att_.openIndex], true, {}};
  } else {
    const AttQuestion& q = attQuestions()[att_.questionIndex];
    att_.question = AttQuestionEvent{att_.subjectId, q.question, false,
                                     {q.options[0], q.options[1], q.options[2], q.options[3]}};
  }
  emit(*att_.question);
  enterPhase(Phase::AttPick, nowMs, att_.open ? kAttWriteMs : kAttPickMs);
}

// ---------------------------------------------------------------- answering

std::string Room::attPick(const std::string& playerId, std::optional<char> option,
                          std::int64_t nowMs) {
  if (phase_ != Phase::AttPick || att_.open) return "wrong phase";
  if (findPlayer(playerId) == nullptr) return "not in a room";
  if (contains(attPickerIds(), playerId)) return "already submitted";
  if (option && (*option < 'A' || *option > 'D')) return "invalid option";
  if (!option && playerId == att_.subjectId) return "invalid option";  // the subject can't pass

  att_.picks.push_back({playerId, option});
  emit(SubmittedEvent{attPickerIds()});
  if (allAttPicked()) advance(nowMs);
  return "";
}

std::string Room::attWrite(const std::string& playerId, const std::string& rawText,
                           std::int64_t nowMs) {
  if (phase_ != Phase::AttPick || !att_.open) return "wrong phase";
  if (findPlayer(playerId) == nullptr) return "not in a room";
  if (contains(attPickerIds(), playerId)) return "already submitted";
  std::string text = trimWhitespace(rawText);
  std::size_t length = utf8Length(text);
  if (length > kAttMaxTextLength) return "invalid answer";
  if (length == 0 && playerId == att_.subjectId) return "invalid answer";  // the subject can't pass

  AttGuess write{playerId, std::nullopt, std::nullopt};
  if (length > 0) write.text = text;
  att_.writes.push_back(write);
  emit(SubmittedEvent{attPickerIds()});
  if (allAttPicked()) advance(nowMs);
  return "";
}

// rules.md: the phase ends early only once every connected player has answered
// or passed AND the subject has answered (even if the subject is away).
bool Room::allAttPicked() const {
  std::vector<std::string> answered = attPickerIds();
  if (!contains(answered, att_.subjectId)) return false;
  for (const Player& p : players_) {
    if (p.connected && !contains(answered, p.id)) return false;
  }
  return true;
}

// Who has answered (picked, written or passed) this question.
std::vector<std::string> Room::attPickerIds() const {
  std::vector<std::string> ids;
  if (att_.open) {
    for (const AttGuess& w : att_.writes) ids.push_back(w.playerId);
  } else {
    for (const AttPrediction& p : att_.picks) ids.push_back(p.playerId);
  }
  return ids;
}

void Room::attOnDisconnect(std::int64_t nowMs) {
  if (phase_ == Phase::AttPick && allAttPicked()) advance(nowMs);
}

// End of step 3. Open-ended goes to judging when there is something to judge.
void Room::finishAttAnswers(std::int64_t nowMs) {
  if (!att_.open) {
    finishAttRound(nowMs);
    return;
  }
  bool subjectAnswered = false;
  bool anyGuess = false;
  for (const AttGuess& w : att_.writes) {
    if (w.playerId == att_.subjectId) subjectAnswered = w.text.has_value();
    else if (w.text) anyGuess = true;
  }
  if (subjectAnswered && anyGuess) {
    startAttJudge(nowMs);
  } else {
    finishAttRound(nowMs);
  }
}

// ---------------------------------------------------------------- judging

// Step 4 (open-ended): the guesses go to the subject only, shuffled, no names.
void Room::startAttJudge(std::int64_t nowMs) {
  std::vector<const AttGuess*> guesses;
  std::string answer;
  for (const AttGuess& w : att_.writes) {
    if (w.playerId == att_.subjectId) answer = w.text.value_or("");
    else if (w.text) guesses.push_back(&w);
  }
  std::shuffle(guesses.begin(), guesses.end(), rng_);

  AttJudgeEvent judge{answer, {}};
  att_.judgeIds.clear();
  for (std::size_t i = 0; i < guesses.size(); ++i) {
    std::string id = "g" + std::to_string(i + 1);
    att_.judgeIds.push_back({id, guesses[i]->playerId});
    judge.guesses.push_back({id, *guesses[i]->text});
  }
  att_.judge = judge;
  emit(judge, att_.subjectId);
  emit(attJudgingEvent());  // the big screen shows the guesses, unnamed, as they're rated
  enterPhase(Phase::AttJudge, nowMs);
}

// The guess behind a judging id ("g2"), or nullptr.
AttGuess* Room::attGuessById(const std::string& guessId) {
  for (const auto& [id, guesser] : att_.judgeIds) {
    if (id != guessId) continue;
    for (AttGuess& w : att_.writes) {
      if (w.playerId == guesser) return &w;
    }
  }
  return nullptr;
}

// ATT_JUDGING: the ATT_JUDGE order with the marks so far. No names, no answer.
AttJudgingEvent Room::attJudgingEvent() const {
  AttJudgingEvent live;
  if (!att_.judge) return live;
  for (const AttJudgeItem& item : att_.judge->guesses) {
    std::optional<std::string> mark;
    for (const auto& [id, guesser] : att_.judgeIds) {
      if (id != item.id) continue;
      for (const AttGuess& w : att_.writes) {
        if (w.playerId == guesser) mark = w.mark;
      }
    }
    live.guesses.push_back({item.id, item.text, mark});
  }
  return live;
}

std::string Room::attRate(const std::string& playerId, const std::string& guessId,
                          const std::string& mark, std::int64_t /*nowMs*/) {
  if (phase_ != Phase::AttJudge) return "wrong phase";
  if (playerId != att_.subjectId) return "not the subject";
  AttGuess* guess = attGuessById(guessId);
  if (guess == nullptr || !isAttMark(mark)) return "invalid mark";
  guess->mark = mark;
  emit(attJudgingEvent());
  return "";
}

std::string Room::attMark(const std::string& playerId,
                          const std::vector<std::pair<std::string, std::string>>& marks,
                          std::int64_t nowMs) {
  if (phase_ != Phase::AttJudge) return "wrong phase";
  if (playerId != att_.subjectId) return "not the subject";
  for (const auto& [id, mark] : marks) {
    bool known = std::any_of(att_.judgeIds.begin(), att_.judgeIds.end(),
                             [&](const auto& j) { return j.first == id; });
    if (!known || !isAttMark(mark)) return "invalid mark";
  }
  for (const auto& [id, mark] : marks) {
    if (AttGuess* guess = attGuessById(id)) guess->mark = mark;
  }
  advance(nowMs);  // -> finishAttRound
  return "";
}

// ---------------------------------------------------------------- reveal

// Step 5: score, record stats for the awards, and reveal.
void Room::finishAttRound(std::int64_t nowMs) {
  AttResultEvent result;
  result.subjectId = att_.subjectId;
  result.open = att_.open;

  if (!att_.open) {
    for (const AttPrediction& p : att_.picks) {
      if (p.playerId == att_.subjectId) result.answer = p.option;
    }
    // Predictions in join order (the subject's answer is not a prediction).
    for (const Player& pl : players_) {
      for (const AttPrediction& p : att_.picks) {
        if (p.playerId == pl.id && p.playerId != att_.subjectId) result.predictions.push_back(p);
      }
    }
    AttScore score = attPoints(playerIds(), att_.subjectId, result.answer, result.predictions);
    result.perfect = score.perfect;
    result.points = score.points;
  } else {
    for (const AttGuess& w : att_.writes) {
      if (w.playerId == att_.subjectId) result.answerText = w.text;
    }
    // Guesses in join order. An unmarked guess (time ran out) counts as "nope".
    for (const Player& pl : players_) {
      for (const AttGuess& w : att_.writes) {
        if (w.playerId != pl.id || w.playerId == att_.subjectId) continue;
        AttGuess g = w;
        if (g.text && result.answerText && !g.mark) g.mark = "nope";
        if (!result.answerText) g.mark.reset();  // nothing was judged
        result.guesses.push_back(g);
      }
    }
    result.points = attOpenPoints(playerIds(), att_.subjectId, result.answerText.has_value(),
                                  result.guesses);
  }

  for (const PointsDelta& d : result.points) {
    if (Player* p = findPlayerMutable(d.playerId)) p->score += d.delta;
  }

  // Awards bookkeeping: only rounds where the subject answered count. An
  // open-ended guess counts as a prediction, and as correct if "nailed".
  if (result.answer) {
    for (const AttPrediction& p : result.predictions) {
      if (!p.option) continue;  // a pass is not a prediction
      ++stats_.predictionsMade[p.playerId];
      ++stats_.subjectPredictions[att_.subjectId];
      if (*p.option == *result.answer) {
        ++stats_.correctPredictions[p.playerId];
        ++stats_.subjectCorrect[att_.subjectId];
      }
    }
  }
  if (result.answerText) {
    for (const AttGuess& g : result.guesses) {
      if (!g.text) continue;
      ++stats_.predictionsMade[g.playerId];
      ++stats_.subjectPredictions[att_.subjectId];
      if (g.mark == std::optional<std::string>("nailed")) {
        ++stats_.correctPredictions[g.playerId];
        ++stats_.subjectCorrect[att_.subjectId];
      }
    }
  }

  att_.result = result;
  emit(std::move(result));
  enterPhase(Phase::AttReveal, nowMs);  // ROOM_STATE carries the new scores.
}

// ---------------------------------------------------------------- catch-up

// What a rejoining player needs to rebuild an Around the Table screen.
void Room::attCatchUp(const std::string& playerId) {
  if (phase_ != Phase::AttChoose && phase_ != Phase::AttPick && phase_ != Phase::AttJudge &&
      phase_ != Phase::AttReveal) {
    return;
  }
  emit(attSubjectEvent(), playerId);
  if (phase_ == Phase::AttChoose && playerId == att_.subjectId) emit(attPreview(), playerId);
  if (att_.question) emit(*att_.question, playerId);
  if (phase_ == Phase::AttPick) emit(SubmittedEvent{attPickerIds()}, playerId);
  if (phase_ == Phase::AttJudge && playerId == att_.subjectId && att_.judge) emit(*att_.judge, playerId);
  if (phase_ == Phase::AttJudge) emit(attJudgingEvent(), playerId);
  if (phase_ == Phase::AttReveal && att_.result) emit(*att_.result, playerId);
}

// The same for a display: room-wide messages only (never the preview or the
// guesses being judged).
void Room::attSnapshot(std::vector<Event>& events) const {
  events.push_back(attSubjectEvent());
  if (att_.question) events.push_back(*att_.question);
  if (phase_ == Phase::AttPick) events.push_back(SubmittedEvent{attPickerIds()});
  if (phase_ == Phase::AttJudge) events.push_back(attJudgingEvent());
  if (phase_ == Phase::AttReveal && att_.result) events.push_back(*att_.result);
}

std::vector<std::string> Room::playerIds() const {
  std::vector<std::string> ids;
  for (const Player& p : players_) ids.push_back(p.id);
  return ids;
}

}  // namespace feast
