// Around the Table, open-ended rounds ("The Group Knows You", rules.md Game 3).

#include <algorithm>
#include <map>
#include <set>

#include <nlohmann/json.hpp>

#include "game/att.h"
#include "game/content.h"
#include "game/room.h"
#include "server/room_manager.h"
#include "test_framework.h"
#include "test_helpers.h"

using namespace feast;
using namespace testhelp;

// ================================================================ pure scoring

namespace {
AttGuess guess(const std::string& id, const char* text, const char* mark) {
  return AttGuess{id, text ? std::optional<std::string>(text) : std::nullopt,
                  mark ? std::optional<std::string>(mark) : std::nullopt};
}
int deltaFor(const std::vector<PointsDelta>& points, const std::string& id) {
  for (const PointsDelta& d : points) {
    if (d.playerId == id) return d.delta;
  }
  return -1;
}
}  // namespace

TEST(open_points_by_mark) {
  std::vector<AttGuess> g = {guess("a", "pizza", "nailed"), guess("b", "tacos", "close"),
                             guess("c", "salad", "nope"), guess("d", nullptr, nullptr)};
  auto p = attOpenPoints({"subj", "a", "b", "c", "d"}, "subj", true, g);
  CHECK_EQ(deltaFor(p, "a"), 100);
  CHECK_EQ(deltaFor(p, "b"), 50);
  CHECK_EQ(deltaFor(p, "c"), 0);
  CHECK_EQ(deltaFor(p, "d"), 0);  // passed
  CHECK_EQ(deltaFor(p, "subj"), 0);
}

TEST(open_points_need_the_subjects_answer) {
  auto p = attOpenPoints({"subj", "a"}, "subj", false, {guess("a", "pizza", "nailed")});
  CHECK_EQ(deltaFor(p, "a"), 0);
}

TEST(open_marks) {
  CHECK(isAttMark("nailed") && isAttMark("close") && isAttMark("nope"));
  CHECK(!isAttMark("") && !isAttMark("yes"));
}

// Content can grow (questions get added); just check it's usable.
TEST(open_question_bank) {
  const std::vector<const char*>& qs = attOpenQuestions();
  CHECK(qs.size() >= std::size_t(10));
  std::set<std::string> seen;
  for (const char* q : qs) {
    CHECK(std::string(q).size() > 0);
    CHECK(seen.insert(q).second);  // no duplicates
  }
}

// ================================================================ in a Room

namespace {

struct OpenGame : Setup {
  std::string subject;
  std::vector<Outgoing> events;
  explicit OpenGame(int count = 4) : Setup(count) {
    room.startMatch(host(), T0);
    room.takeOutbox();
    nextUntil(*this, Phase::AttChoose);
    events = room.takeOutbox();
    for (const AttSubjectEvent& e : eventsOf<AttSubjectEvent>(events)) subject = e.subjectId;
  }
  std::vector<std::string> others() const {
    std::vector<std::string> ids;
    for (const JoinResult& p : players) {
      if (p.playerId != subject) ids.push_back(p.playerId);
    }
    return ids;
  }
  // Subject chooses open-ended; everyone writes.
  void goOpen() { room.attContinue(subject, true, T0); }
};

}  // namespace

TEST(open_preview_offers_both_privately) {
  OpenGame g;
  std::vector<AttPreviewEvent> previews = eventsOf<AttPreviewEvent>(g.events);
  CHECK_EQ(previews.size(), std::size_t(1));
  if (previews.empty()) return;
  CHECK(!previews[0].openQuestion.empty());
  CHECK_EQ(previews[0].options.size(), std::size_t(4));
  for (const Outgoing& o : g.events) {
    if (std::holds_alternative<AttPreviewEvent>(o.event)) CHECK_EQ(o.toPlayerId, g.subject);
  }
}

TEST(open_skip_replaces_both_questions) {
  OpenGame g;
  AttPreviewEvent first = eventsOf<AttPreviewEvent>(g.events).at(0);
  g.room.attSkip(g.subject, T0);
  AttPreviewEvent second = eventsOf<AttPreviewEvent>(g.room.takeOutbox()).at(0);
  CHECK(second.openQuestion != first.openQuestion);
  CHECK(second.question != first.question);
}

TEST(open_chosen_question_goes_to_everyone_without_options) {
  OpenGame g;
  std::string openQ = eventsOf<AttPreviewEvent>(g.events).at(0).openQuestion;
  g.goOpen();
  CHECK_EQ(g.room.phase(), Phase::AttPick);
  CHECK(g.room.deadlineMs() == std::optional<std::int64_t>(T0 + 60'000));  // 60 s to type
  std::vector<Outgoing> out = g.room.takeOutbox();
  std::vector<AttQuestionEvent> q = eventsOf<AttQuestionEvent>(out);
  CHECK_EQ(q.size(), std::size_t(1));
  if (q.empty()) return;
  CHECK(q[0].open);
  CHECK(q[0].options.empty());
  CHECK_EQ(q[0].question, openQ);
}

TEST(open_deadline_while_choosing_plays_multiple_choice) {
  OpenGame g;
  g.room.tick(T0 + 20'000);
  std::vector<AttQuestionEvent> q = eventsOf<AttQuestionEvent>(g.room.takeOutbox());
  CHECK(!q.empty() && !q[0].open && q[0].options.size() == 4);
}

TEST(open_write_validation) {
  OpenGame g;
  g.goOpen();
  std::vector<std::string> o = g.others();
  CHECK_EQ(g.room.attPick(o[0], 'A', T0), std::string("wrong phase"));  // not multiple choice
  CHECK_EQ(g.room.attWrite(g.subject, "   ", T0), std::string("invalid answer"));  // subject can't pass
  CHECK_EQ(g.room.attWrite(o[0], std::string(81, 'x'), T0), std::string("invalid answer"));
  CHECK_EQ(g.room.attWrite(o[0], std::string(80, 'x'), T0), std::string(""));
  CHECK_EQ(g.room.attWrite(o[0], "again", T0), std::string("already submitted"));
  CHECK_EQ(g.room.attWrite(o[1], "", T0), std::string(""));  // pass
}

TEST(open_writes_stay_secret) {
  OpenGame g;
  g.goOpen();
  g.room.takeOutbox();
  g.room.attWrite(g.subject, "Sleeping in", T0);
  std::vector<Outgoing> out = g.room.takeOutbox();
  CHECK_EQ(out.size(), std::size_t(1));  // SUBMITTED only
  CHECK_EQ(eventsOf<SubmittedEvent>(out).size(), std::size_t(1));
}

TEST(open_judging_is_private_shuffled_and_anonymous) {
  OpenGame g;
  g.goOpen();
  std::vector<std::string> o = g.others();
  g.room.attWrite(g.subject, "Sleeping in", T0);
  g.room.attWrite(o[0], "Gaming all day", T0);
  g.room.attWrite(o[1], "Sleep", T0);
  g.room.takeOutbox();
  g.room.attWrite(o[2], "", T0);  // pass, and the last one: judging starts
  CHECK_EQ(g.room.phase(), Phase::AttJudge);
  CHECK(g.room.deadlineMs() == std::optional<std::int64_t>(T0 + 60'000));
  std::vector<Outgoing> out = g.room.takeOutbox();
  int judges = 0;
  for (const Outgoing& o2 : out) {
    if (const AttJudgeEvent* j = std::get_if<AttJudgeEvent>(&o2.event)) {
      ++judges;
      CHECK_EQ(o2.toPlayerId, g.subject);  // never room-wide
      CHECK_EQ(j->answer, std::string("Sleeping in"));
      CHECK_EQ(j->guesses.size(), std::size_t(2));  // the pass is left out
      std::set<std::string> texts;
      for (const AttJudgeItem& item : j->guesses) {
        texts.insert(item.text);
        CHECK(item.id.rfind("g", 0) == 0);  // ids like "g1", never player ids
      }
      CHECK(texts.count("Gaming all day") == 1 && texts.count("Sleep") == 1);
    }
  }
  CHECK_EQ(judges, 1);
  for (const Event& e : g.room.displaySnapshot()) CHECK(!std::holds_alternative<AttJudgeEvent>(e));
}

TEST(open_marks_score_and_reveal_with_names) {
  OpenGame g;
  std::map<std::string, int> before;
  for (const Player& p : g.room.players()) before[p.id] = p.score;
  g.goOpen();
  std::vector<std::string> o = g.others();
  g.room.attWrite(g.subject, "Sleeping in", T0);
  g.room.attWrite(o[0], "Sleeping in late", T0);
  g.room.attWrite(o[1], "A nap", T0);
  g.room.attWrite(o[2], "Skydiving", T0);
  AttJudgeEvent j = eventsOf<AttJudgeEvent>(g.room.takeOutbox()).at(0);
  std::map<std::string, std::string> idOf;  // text -> id
  for (const AttJudgeItem& item : j.guesses) idOf[item.text] = item.id;

  CHECK_EQ(g.room.attMark(o[0], {}, T0), std::string("not the subject"));
  CHECK_EQ(g.room.attMark(g.subject, {{"g99", "nailed"}}, T0), std::string("invalid mark"));
  CHECK_EQ(g.room.attMark(g.subject, {{idOf["A nap"], "yes"}}, T0), std::string("invalid mark"));
  CHECK_EQ(g.room.phase(), Phase::AttJudge);  // bad marks change nothing

  // "Skydiving" left unmarked: counts as nope.
  CHECK_EQ(g.room.attMark(g.subject, {{idOf["Sleeping in late"], "nailed"}, {idOf["A nap"], "close"}}, T0),
           std::string(""));
  CHECK_EQ(g.room.phase(), Phase::AttReveal);
  std::vector<AttResultEvent> r = eventsOf<AttResultEvent>(g.room.takeOutbox());
  CHECK_EQ(r.size(), std::size_t(1));
  if (r.empty()) return;
  CHECK(r[0].open);
  CHECK(r[0].answerText == std::optional<std::string>("Sleeping in"));
  CHECK_EQ(r[0].guesses.size(), std::size_t(3));
  std::map<std::string, std::string> markOf;
  for (const AttGuess& gs : r[0].guesses) markOf[gs.playerId] = gs.mark.value_or("-");
  CHECK_EQ(markOf[o[0]], std::string("nailed"));
  CHECK_EQ(markOf[o[1]], std::string("close"));
  CHECK_EQ(markOf[o[2]], std::string("nope"));
  CHECK_EQ(g.room.findPlayer(o[0])->score - before[o[0]], 100);
  CHECK_EQ(g.room.findPlayer(o[1])->score - before[o[1]], 50);
  CHECK_EQ(g.room.findPlayer(o[2])->score - before[o[2]], 0);
  CHECK_EQ(g.room.findPlayer(g.subject)->score - before[g.subject], 0);
}

TEST(open_judging_deadline_counts_unmarked_as_nope) {
  OpenGame g;
  g.goOpen();
  std::vector<std::string> o = g.others();
  g.room.attWrite(g.subject, "Sleeping in", T0);
  for (const std::string& id : o) g.room.attWrite(id, "Sleep", T0);
  CHECK_EQ(g.room.phase(), Phase::AttJudge);
  g.room.takeOutbox();
  g.room.tick(T0 + 60'000);
  CHECK_EQ(g.room.phase(), Phase::AttReveal);
  std::vector<AttResultEvent> r = eventsOf<AttResultEvent>(g.room.takeOutbox());
  CHECK(!r.empty());
  if (!r.empty()) {
    for (const AttGuess& gs : r[0].guesses) CHECK(gs.mark == std::optional<std::string>("nope"));
  }
}

TEST(open_nobody_guessed_skips_judging) {
  OpenGame g;
  g.goOpen();
  g.room.attWrite(g.subject, "Sleeping in", T0);
  for (const std::string& id : g.others()) g.room.attWrite(id, "", T0);  // all pass
  CHECK_EQ(g.room.phase(), Phase::AttReveal);
}

TEST(open_subject_silent_no_judging_no_points) {
  OpenGame g;
  std::map<std::string, int> before;
  for (const Player& p : g.room.players()) before[p.id] = p.score;
  g.goOpen();
  for (const std::string& id : g.others()) g.room.attWrite(id, "Sleep", T0);
  CHECK_EQ(g.room.phase(), Phase::AttPick);  // still waits for the subject
  g.room.takeOutbox();
  g.room.tick(T0 + 60'000);
  CHECK_EQ(g.room.phase(), Phase::AttReveal);  // no judging without an answer
  std::vector<AttResultEvent> r = eventsOf<AttResultEvent>(g.room.takeOutbox());
  CHECK(!r.empty() && !r[0].answerText.has_value());
  for (const Player& p : g.room.players()) CHECK_EQ(p.score, before[p.id]);
}

TEST(open_rejoin_during_judging) {
  OpenGame g;
  g.goOpen();
  std::vector<std::string> o = g.others();
  g.room.attWrite(g.subject, "Sleeping in", T0);
  for (const std::string& id : o) g.room.attWrite(id, "Sleep", T0);
  g.room.disconnect(g.subject, T0);
  g.room.disconnect(o[0], T0);
  g.room.takeOutbox();
  const JoinResult* subj = nullptr;
  const JoinResult* other = nullptr;
  for (const JoinResult& p : g.players) {
    if (p.playerId == g.subject) subj = &p;
    if (p.playerId == o[0]) other = &p;
  }
  g.room.rejoin(subj->token, T0);
  CHECK_EQ(eventsOf<AttJudgeEvent>(g.room.takeOutbox()).size(), std::size_t(1));
  g.room.rejoin(other->token, T0);
  CHECK(eventsOf<AttJudgeEvent>(g.room.takeOutbox()).empty());
}

TEST(open_nailed_counts_for_mind_reader) {
  OpenGame g;
  g.goOpen();
  std::vector<std::string> o = g.others();
  g.room.attWrite(g.subject, "Sleeping in", T0);
  g.room.attWrite(o[0], "Sleeping in", T0);
  g.room.attWrite(o[1], "", T0);
  g.room.attWrite(o[2], "", T0);
  AttJudgeEvent j = eventsOf<AttJudgeEvent>(g.room.takeOutbox()).at(0);
  g.room.attMark(g.subject, {{j.guesses.at(0).id, "nailed"}}, T0);
  // Skip ahead to the awards.
  g.room.takeOutbox();
  for (int i = 0; i < 40 && g.room.phase() != Phase::MatchOver; ++i) {
    g.room.next(g.room.hostId(), T0);
  }
  std::vector<MatchOverEvent> over = eventsOf<MatchOverEvent>(g.room.takeOutbox());
  CHECK(!over.empty());
  if (over.empty()) return;
  bool found = false;
  for (const AwardSummary& a : over[0].awards) {
    if (a.id == "mind_reader") found = std::find(a.playerIds.begin(), a.playerIds.end(), o[0]) != a.playerIds.end();
  }
  CHECK(found);
}

// ================================================================ over JSON

TEST(server_open_round_over_json) {
  using nlohmann::json;
  auto msg = [](const std::string& type, json payload) {
    return json{{"type", type}, {"payload", payload}}.dump();
  };
  auto sent = [](const Actions& a, ConnId conn, const std::string& type) {
    std::vector<json> got;
    for (const OutgoingText& s : a.sends) {
      json m = json::parse(s.text);
      if (s.conn == conn && m["type"] == type) got.push_back(m["payload"]);
    }
    return got;
  };
  RoomManager m(false, 7);
  Actions a = m.handleMessage(1, msg("CREATE_ROOM", {{"name", "P1"}}), T0);
  std::string code = sent(a, 1, "JOINED").at(0)["code"];
  std::map<std::string, ConnId> connOf;
  connOf[sent(a, 1, "JOINED").at(0)["playerId"]] = 1;
  for (ConnId c = 2; c <= 4; ++c) {
    Actions j = m.handleMessage(c, msg("JOIN_ROOM", {{"code", code}, {"name", "P" + std::to_string(c)}}), T0);
    connOf[sent(j, c, "JOINED").at(0)["playerId"]] = c;
  }
  m.handleMessage(9, msg("WATCH_ROOM", {{"code", code}}), T0);
  m.handleMessage(1, msg("START_MATCH", json::object()), T0);
  Actions turn;
  for (int i = 0; i < 40 && sent(turn, 9, "ATT_SUBJECT").empty(); ++i) {
    turn = m.handleMessage(1, msg("NEXT", json::object()), T0);
  }
  ConnId subject = connOf[sent(turn, 9, "ATT_SUBJECT").at(0)["subjectId"]];
  json preview = sent(turn, subject, "ATT_PREVIEW").at(0);
  CHECK(preview["openQuestion"].is_string());

  CHECK(!sent(m.handleMessage(subject, msg("ATT_CONTINUE", {{"kind", "maybe"}}), T0), subject, "ERROR").empty());
  Actions go = m.handleMessage(subject, msg("ATT_CONTINUE", {{"kind", "open"}}), T0);
  json q = sent(go, 9, "ATT_QUESTION").at(0);
  CHECK_EQ(q["open"], true);
  CHECK_EQ(q["question"], preview["openQuestion"]);
  CHECK(q["options"].empty());

  m.handleMessage(subject, msg("ATT_WRITE", {{"text", "Sleeping in"}}), T0);
  Actions last;
  for (ConnId c = 1; c <= 4; ++c) {
    if (c != subject) last = m.handleMessage(c, msg("ATT_WRITE", {{"text", "Sleep"}}), T0);
  }
  std::vector<json> judge = sent(last, subject, "ATT_JUDGE");
  CHECK_EQ(judge.size(), std::size_t(1));
  CHECK(sent(last, 9, "ATT_JUDGE").empty());  // never to the display
  if (judge.empty()) return;
  json marks = json::array();
  for (const json& gj : judge[0]["guesses"]) marks.push_back({{"id", gj["id"]}, {"mark", "close"}});
  CHECK(!sent(m.handleMessage(subject, msg("ATT_MARK", {{"marks", "all"}}), T0), subject, "ERROR").empty());
  Actions done = m.handleMessage(subject, msg("ATT_MARK", {{"marks", marks}}), T0);
  std::vector<json> result = sent(done, 9, "ATT_RESULT");
  CHECK_EQ(result.size(), std::size_t(1));
  if (result.empty()) return;
  CHECK_EQ(result[0]["open"], true);
  CHECK_EQ(result[0]["answerText"], "Sleeping in");
  CHECK_EQ(result[0]["guesses"].size(), std::size_t(3));
  CHECK_EQ(result[0]["guesses"][0]["mark"], "close");
}
