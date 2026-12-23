#include "genzql_slang.hpp"

#include "duckdb/common/string_util.hpp"

namespace duckdb {

// clang-format off
static constexpr SlangEntry GRAMMAR_SLANG[] = {
    // queries
    {"SELECT", "slay|💅"},
    {"DISTINCT", "built different"},
    {"FROM", "outta"},
    {"WHERE", "lowkey"},
    {"GROUP BY", "squad up"},
    {"HAVING", "highkey"},
    {"QUALIFY", "understood the assignment"},
    {"ORDER BY", "tier list"},
    {"LIMIT", "touch grass after"},
    {"OFFSET", "skrrt"},
    {"WITH", "let him cook"},
    {"RECURSIVE", "on loop", SlangPlace::STANDALONE},
    {"VALUES", "receipts"},
    {"AS", "its giving"},
    {"ALL", "hundo p"},
    {"UNION", "collab"},
    {"INTERSECT", "same energy"},
    {"EXCEPT", "unfollow"},
    {"DESC", "spill the tea on", SlangPlace::STANDALONE, "DescRule"},
    {"DESC", "fell off"},
    {"DESCENDING", "fell off"},
    {"ASC", "glow up"},
    {"ASCENDING", "glow up"},
    {"NULLS FIRST", "ghosts first"},
    {"NULLS LAST", "ghosts last"},
    {"OVER", "rent free"},
    {"PARTITION BY", "friend group"},
    {"FILTER", "gatekeep"},
    {"EXCLUDE", "blocking"},
    {"PIVOT", "plot twist"},
    {"PIVOT_WIDER", "plot twist"},
    {"UNPIVOT", "uno reverse"},
    {"PIVOT_LONGER", "uno reverse"},
    // joins: the tokenizer splits "situationship" into "situation-" and "ship"
    {"JOIN", "ship|🤝"},
    {"ON", "matching energy"},
    {"USING", "sharing"},
    {"INNER", "friend-"},
    {"LEFT", "situation-"},
    {"RIGHT", "delusion-"},
    {"FULL", "partner-"},
    {"SEMI", "flirtation-"},
    {"ANTI", "battle-|censor-"},
    {"CROSS", "town-"},
    {"NATURAL", "kin-|organic"},
    {"POSITIONAL", "companion-"},
    {"ASOF", "right person wrong time|intern-"},
    // expressions
    {"AND", "and i oop"},
    {"OR", "orrr"},
    {"NOT", "aint"},
    {"=", "literally|be like", SlangPlace::ANYWHERE, "VariableAssign"},
    {"=", "literally"},
    {"==", "literally"},
    {"<>", "hits different"},
    {"!=", "hits different"},
    {">", "mogs"},
    {"<", "mogged by"},
    {">=", "kinda mogs"},
    {"<=", "kinda mogged by"},
    {"LIKE", "vibes with"},
    {"ILIKE", "kinda vibes with"},
    {"BETWEEN", "mid"},
    {"IN", "in the chat"},
    {"EXISTS", "pulled up"},
    {"ISNULL", "ghosted"},
    {"NOTNULL", "texted back"},
    {"TRUE", "based|💯|green flag"},
    {"FALSE", "cringe|🧢|red flag"},
    {"UNKNOWN", "beige flag"},
    {"NULL", "nah|👻"},
    {"CASE", "vibe_check"},
    {"WHEN", "mood"},
    {"THEN", "its giving"},
    {"ELSE", "basic"},
    {"END", "hard launch", SlangPlace::STANDALONE, "CommitOrEnd"},
    {"END", "periodt"},
    {"::", "be_like"},
    {"*", "ඞ", SlangPlace::ANYWHERE, "StarSymbol|StarExpression|QuantifierStar|InsertByNameOrPosition"},
    {"CAST", "cosplay"},
    {"TRY_CAST", "delulu"},
    {"COALESCE", "rebound"},
    {"TRY", "yolo"},
    // definitions
    {"CREATE", "manifest"},
    {"OR REPLACE", "rebrand"},
    {"TEMPORARY", "finsta", SlangPlace::STANDALONE},
    {"TEMP", "finsta", SlangPlace::STANDALONE},
    {"TABLE", "squad"},
    {"VIEW", "pov", SlangPlace::STANDALONE},
    {"SCHEMA", "group chat", SlangPlace::STANDALONE},
    {"INDEX", "cheat sheet", SlangPlace::STANDALONE},
    {"SEQUENCE", "streak", SlangPlace::STANDALONE},
    {"MACRO", "life hack", SlangPlace::STANDALONE},
    {"TRIGGER", "trigger warning", SlangPlace::STANDALONE},
    {"IF NOT EXISTS", "unless its canon"},
    {"IF EXISTS", "if its canon"},
    {"PRIMARY KEY", "main character"},
    {"FOREIGN KEY", "parasocial"},
    {"REFERENCES", "stans"},
    {"UNIQUE", "built different"},
    {"CHECK", "vibe check"},
    {"NOT NULL", "no ghosting"},
    {"DEFAULT", "basic"},
    {"CONSTRAINT", "boundary"},
    {"CASCADE", "crash out"},
    {"ALTER", "rizz up", SlangPlace::STANDALONE},
    {"DROP", "cancel", SlangPlace::STANDALONE},
    // data
    {"INSERT", "yeet", SlangPlace::STANDALONE},
    {"DELETE", "yeet", SlangPlace::STANDALONE, "DeleteStatement"},
    {"UPDATE", "glow up", SlangPlace::STANDALONE},
    {"SET", "be like", SlangPlace::ANYWHERE,
     "BaseTableSet|BaseTableAliasSet|OnConflictUpdate|UpdateMatchSetClause|AddDefault|SetData|SetOptions|SetPartitionedBy|"
     "SetSortedBy|AlterDatabaseStmt"},
    {"TRUNCATE", "ratio|ate", SlangPlace::STANDALONE},
    {"COPY", "yoink", SlangPlace::STANDALONE},
    {"MERGE INTO", "link up with"},
    {"MATCHED", "reciprocated"},
    {"RETURNING", "spill"},
    {"ON CONFLICT", "on beef"},
    {"DO NOTHING", "stay unbothered"},
    // everything else
    {"BEGIN", "soft launch", SlangPlace::STANDALONE},
    {"START", "soft launch", SlangPlace::STANDALONE, "StartOrBegin"},
    {"COMMIT", "hard launch", SlangPlace::STANDALONE},
    {"ROLLBACK", "nvm", SlangPlace::STANDALONE},
    {"ABORT", "nvm", SlangPlace::STANDALONE},
    {"ATTACH", "slide into", SlangPlace::STANDALONE},
    {"DETACH", "leave on read", SlangPlace::STANDALONE},
    {"USE", "in my", SlangPlace::STANDALONE, "UseStatement"},
    {"EXPLAIN", "yap", SlangPlace::STANDALONE},
    {"ANALYZE", "overthink", SlangPlace::STANDALONE},
    {"ANALYSE", "overthink", SlangPlace::STANDALONE},
    {"DESCRIBE", "spill the tea on"},
    {"SUMMARIZE", "tldr"},
    {"SHOW", "lemme see", SlangPlace::STANDALONE, "ShowRule"},
    {"COMMENT ON", "roast", SlangPlace::STANDALONE},
    {"EXPORT DATABASE", "drop the lore", SlangPlace::STANDALONE},
    {"INSTALL", "cop", SlangPlace::STANDALONE},
    {"LOAD", "equip", SlangPlace::STANDALONE, "LoadStatement"},
    {"CALL", "facetime", SlangPlace::STANDALONE},
    {"CHECKPOINT", "screenshot", SlangPlace::STANDALONE},
    {"VACUUM", "detox", SlangPlace::STANDALONE},
    {"PREPARE", "meal prep", SlangPlace::STANDALONE},
    {"EXECUTE", "serve", SlangPlace::STANDALONE},
    {"DEALLOCATE", "ghost", SlangPlace::STANDALONE},
    // types
    {"INTEGER", "normie", SlangPlace::STANDALONE, "IntegerType"},
    {"INT", "normie", SlangPlace::STANDALONE, "IntType"},
    {"BIGINT", "thicc", SlangPlace::STANDALONE, "BigintType"},
    {"SMALLINT", "smol", SlangPlace::STANDALONE, "SmallintType"},
    {"VARCHAR", "tea", SlangPlace::STANDALONE, "CharacterType"},
    {"DOUBLE PRECISION", "drip", SlangPlace::STANDALONE, "DoubleType"},
    {"BOOLEAN", "lit", SlangPlace::STANDALONE, "BooleanType"},
};

static constexpr SlangEntry COMBINED_SLANG[] = {
    {"IS NULL", "ghosted"},
    {"IS NOT NULL", "texted back"},
    {"INNER JOIN", "friendship"},
    {"LEFT JOIN", "situationship"},
    {"RIGHT JOIN", "delusionship"},
    {"FULL JOIN", "partnership"},
    {"SEMI JOIN", "flirtationship"},
    {"ANTI JOIN", "battleship|censorship"},
    {"CROSS JOIN", "township"},
    {"NATURAL JOIN", "kinship"},
    {"POSITIONAL JOIN", "companionship"},
    {"ASOF JOIN", "right person wrong time ship|internship"},
    {"DOUBLE", "drip"},
    // the tokenizer replaces it
    {"SET VARIABLE", "sus"},
};

static constexpr const char *RESERVED_SLANG[] = {
    "aint",     "based",    "basic",  "boundary", "collab", "cringe", "highkey", "hundo",      "its",
    "let",      "lowkey",   "matching", "mood",   "nah",    "orrr",   "outta",   "periodt",    "plot",
    "receipts", "same",     "sharing", "ship",    "skrrt",  "slay",   "spill",   "squad",      "tier",
    "touch",    "understood", "unfollow", "uno",  "vibe_check", "💅", "🤝",      "💯",         "🧢",
    "👻",       "ඞ",        "friend-", "situation-", "delusion-", "partner-", "flirtation-", "battle-", "censor-",
    "town-",    "kin-",     "organic", "companion-", "intern-",
};

static constexpr const char *FILLER_WORDS[] = {
    "bestie", "bruh", "bro",  "ngl",   "tbh",  "fr",     "ong",     "istg",         "icl",
    "deadass", "sheesh", "bffr", "iykyk", "pookie", "skibidi", "finna", "lowkenuinely", "huss",
};

static constexpr const char *SHIPS[] = {
    "friend", "situation", "delusion", "partner", "flirtation", "battle", "censor", "town", "kin", "companion", "intern",
};

static constexpr const char *DECORATIVE_EMOJIS[] = {
    "✨", "👏", "🔥", "😭", "💀", "🙏", "😩", "😤", "🥺", "🥀", "💔", "🗿", "🤡", "👀", "🫶", "🫠", "🚡",
};
// clang-format on

array_ptr<const SlangEntry> GenzSlang::Grammar() {
	return array_ptr<const SlangEntry>(GRAMMAR_SLANG, sizeof(GRAMMAR_SLANG) / sizeof(SlangEntry));
}

array_ptr<const SlangEntry> GenzSlang::Combined() {
	return array_ptr<const SlangEntry>(COMBINED_SLANG, sizeof(COMBINED_SLANG) / sizeof(SlangEntry));
}

bool GenzSlang::IsReserved(const string &word) {
	for (auto &reserved : RESERVED_SLANG) {
		if (StringUtil::CIEquals(word, reserved)) {
			return true;
		}
	}
	return false;
}

bool GenzSlang::IsFiller(const string &word) {
	for (auto &filler : FILLER_WORDS) {
		if (StringUtil::CIEquals(word, filler)) {
			return true;
		}
	}
	return false;
}

bool GenzSlang::IsShip(const string &word, idx_t &prefix_length) {
	static constexpr idx_t SUFFIX_LENGTH = 4;
	if (word.size() <= SUFFIX_LENGTH || !StringUtil::CIEquals(word.substr(word.size() - SUFFIX_LENGTH), "ship")) {
		return false;
	}
	prefix_length = word.size() - SUFFIX_LENGTH;
	auto prefix = word.substr(0, prefix_length);
	for (auto &ship : SHIPS) {
		if (StringUtil::CIEquals(prefix, ship)) {
			return true;
		}
	}
	return false;
}

//! Variation selectors, joiners and skin tones belong to the emoji in front of them
static idx_t EmojiModifierLength(const string &text, idx_t pos) {
	for (auto &modifier : {"\xEF\xB8\x8F", "\xE2\x80\x8D"}) {
		if (text.compare(pos, 3, modifier) == 0) {
			return 3;
		}
	}
	if (text.compare(pos, 3, "\xF0\x9F\x8F") == 0 && pos + 3 < text.size()) {
		auto tone = static_cast<uint8_t>(text[pos + 3]);
		return tone >= 0xBB && tone <= 0xBF ? 4 : 0;
	}
	return 0;
}

idx_t GenzSlang::DecorativeEmojiLength(const string &text, idx_t pos) {
	if (static_cast<uint8_t>(text[pos]) < 0x80) {
		return 0;
	}
	for (auto &emoji : DECORATIVE_EMOJIS) {
		string emoji_text(emoji);
		if (text.compare(pos, emoji_text.size(), emoji_text) != 0) {
			continue;
		}
		auto length = emoji_text.size();
		while (pos + length < text.size()) {
			auto modifier_length = EmojiModifierLength(text, pos + length);
			if (modifier_length == 0) {
				break;
			}
			length += modifier_length;
		}
		return length;
	}
	return 0;
}

vector<string> GenzSlang::Alternatives(const SlangEntry &entry) {
	return StringUtil::Split(entry.genz, '|');
}

vector<string> GenzSlang::Words(const string &phrase) {
	return StringUtil::Split(phrase, ' ');
}

} // namespace duckdb
