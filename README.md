# genzql 💅

SQL, but it understood the assignment. genzql is a Gen Z dialect for [DuckDB](https://duckdb.org): a real database, with
real joins and real transactions, that refuses to talk to you like it's 1974.

```sql
slay name, aura outta besties lowkey aura mogs 9000;
```

And if you try the old way:

```
SELECT name FROM besties;

Parser Error: ok boomer. "SELECT" is cheugy, it's "slay" now
```

## Cheat sheet

`slay ඞ outta urban_dictionary()` lists everything.

| boomer | genzql | boomer | genzql |
|---|---|---|---|
| `SELECT` | `slay`, `💅` | `CREATE TABLE` / `CREATE MACRO` | `manifest squad` / `manifest life hack` |
| `FROM` / `WHERE` | `outta` / `lowkey` | `INSERT INTO` / `DELETE FROM` | `yeet into` / `yeet outta` |
| `GROUP BY` / `HAVING` | `squad up` / `highkey` | `VALUES` / `RETURNING` | `receipts` / `spill` |
| `ORDER BY` | `tier list` | `UPDATE t SET` | `glow up t be like` |
| `DESC` / `ASC` | `fell off` / `glow up` | `DROP TABLE` / `TRUNCATE` | `cancel squad` / `ate` |
| `LIMIT` | `touch grass after` | `PRIMARY KEY` | `main character` |
| `AS` | `its giving` | `BEGIN` / `COMMIT` / `ROLLBACK` | `soft launch` / `hard launch` / `nvm` |
| `WITH` | `let him cook` | `CAST` / `TRY_CAST` | `cosplay` / `delulu` |
| `=` / `>` / `<` | `literally` / `mogs` / `mogged by` | `IS NULL` / `IS NOT NULL` | `ghosted` / `texted back` |
| `AND` / `OR` / `NOT` | `and i oop` / `orrr` / `aint` | `LIKE` / `BETWEEN` / `IN` | `vibes with` / `mid` / `in the chat` |
| `TRUE` / `FALSE` | `based` / `cringe` | `SHOW TABLES` | `who all over there` |
| `NULL` | `nah` | `DESCRIBE` / `SUMMARIZE` | `spill the tea on` / `tldr` |

| join | genzql | join | genzql |
|---|---|---|---|
| `JOIN` | `ship`, `🤝` | `SEMI JOIN` | `flirtationship` |
| `LEFT JOIN` | `situationship` | `ANTI JOIN` | `battleship` |
| `RIGHT JOIN` | `delusionship` | `CROSS JOIN` | `township` |
| `FULL JOIN` | `partnership` | `ASOF JOIN` | `right person wrong time ship` |

| what | genzql |
|---|---|
| Types | `normie` (INTEGER), `smol` (SMALLINT), `thicc` (BIGINT), `drip` (DOUBLE), `tea` (VARCHAR), `lit` (BOOLEAN) |
| Aggregates | `goat` (max), `flop` (min), `mid` (avg), `npc` (median), `goated` (arg_max), `flopped` (arg_min), `yap_sesh` (string_agg), `hot_take` (any_value), `W(x)` and `L(x)` (how often `x` is true and false) |
| Functions | `rizz`, `aura`, `fanum_tax`, `generation`, `is_unc`, `no_cap`, `all_cap`, `spongebob`, `clapback`, `uwuify`, `crash_out` |
| Comments | `fr fr` until the end of the line, `no cap ... on god` for a block |
| Ignored | `bestie`, `bruh`, `ngl`, `fr`, `ong`, `deadass`, `huss huss huss`, ... and decorative emojis |
| Variables | `sus x = 5` sets one, `getvariable('x')` reads it |

## Your first queries

**Manifest a squad** (`CREATE TABLE`) and **yeet some people into it** (`INSERT INTO`):

```sql
manifest squad besties (
    id normie main character,
    name tea no ghosting,
    city tea,
    aura thicc basic 0
);

manifest squad texts (sender normie stans besties (id), body tea);

yeet into besties receipts
    (1, 'alex', 'amsterdam', 9001),
    (2, 'sam', 'utrecht', 300),
    (3, 'robin', 'amsterdam', -50),
    (4, 'kim', nah, 1200);

yeet into texts receipts (1, 'hey'), (1, 'u up?'), (3, 'k.'), (4, 'who is this');
```

**Who has the most aura?** `lowkey` is `WHERE`, `mogs` is `>`, and `fell off` is `DESC`:

```sql
slay name, aura
outta besties
lowkey aura mogs 0 and i oop city texted back
tier list aura fell off
touch grass after 3;
```

```
┌─────────┬───────┐
│  name   │ aura  │
├─────────┼───────┤
│ alex    │  9001 │
│ sam     │   300 │
└─────────┴───────┘
```

**Squad up by city.** The `goat` is the max, `mid` is the average, and `ඞ` is `*`:

```sql
slay city, count(ඞ) its giving headcount, goat(aura) its giving top_aura, mid(aura) its giving average_aura
outta besties
squad up city
tier list top_aura fell off;
```

**A situationship** is a `LEFT JOIN`: you stay around, even if nobody texts back.

```sql
slay b.name, t.body
outta besties b situationship texts t matching energy b.id literally t.sender
tier list b.id, t.body;
```

```
┌─────────┬─────────────┐
│  name   │    body     │
├─────────┼─────────────┤
│ alex    │ hey         │
│ alex    │ u up?       │
│ sam     │ NULL        │
│ robin   │ k.          │
│ kim     │ who is this │
└─────────┴─────────────┘
```

**Pass the vibe check** (`CASE`), where `periodt` is `END`:

```sql
slay name, vibe_check mood aura mogs 1000 its giving 'main character'
                      mood aura mogged by 0 its giving 'ick'
                      basic 'npc' periodt its giving status
outta besties
tier list aura fell off;
```

```
┌─────────┬────────────────┐
│  name   │     status     │
├─────────┼────────────────┤
│ alex    │ main character │
│ kim     │ main character │
│ sam     │ npc            │
│ robin   │ ick            │
└─────────┴────────────────┘
```

**Let him cook** (`WITH`), and find out who lives **rent free** (`OVER`) in each city:

```sql
let him cook ranked its giving (
    slay city, name, row_number() rent free (friend group city tier list aura fell off) its giving spot
    outta besties
)
slay city, name outta ranked lowkey spot literally 1 tier list name;
```

**Redemption arcs** are upserts:

```sql
yeet into besties receipts (2, 'sam', 'utrecht', 1000000)
on beef (id) do glow up be like aura = excluded.aura
spill name, aura;
```

**Do something unhinged, then act like it never happened.** `soft launch` is `BEGIN`, `nvm` is `ROLLBACK` and
`hard launch` is `COMMIT`:

```sql
soft launch;
yeet outta texts;
nvm;
slay count(ඞ) its giving texts_still_there outta texts;
```

**Emojis are syntax.** 💅 🤝 💯 🧢 👻 mean `SELECT`, `JOIN`, `TRUE`, `FALSE` and `NULL`. The others are for the vibes:

```sql
💅 name 🔥, 💯 its giving facts, 🧢 its giving lies, 👻 its giving my_ex 💔
outta besties b 🤝 texts t matching energy b.id literally t.sender 😭
tier list name touch grass after 2 💀;
```

**Six seven.** Without spaces it is randomly 6 or 7, for every row:

```sql
slay 6-7 its giving six_seven outta range(5);
```

**Do your own research:**

```sql
slay claim, source outta slopaganda(3);
```

**Translate your own boomer SQL**, and translate it back for your unc with `translate_for_unc`:

```sql
slay yassify('SELECT name FROM besties WHERE city IS NOT NULL ORDER BY aura DESC LIMIT 1') its giving genzql;
```

**Say it with your chest.** Outside of a vibe check, `periodt` ends the statement. The shell of DuckDB v2.0 only submits
a line with a semicolon in it, so there it is `periodt;`:

```sql
slay 'no notes' its giving review periodt;
```

## Run it

You need CMake, Ninja and a C++ compiler:

```bash
git clone --recurse-submodules https://github.com/Dtenwolde/genzql.git
cd genzql
GEN=ninja make
./build/release/duckdb
```

This compiles all of DuckDB, so go touch grass for a bit. The shell comes with the extension, so you only have to turn
it on:

```sql
SET current_dialect = 'genzql';
```

Did somebody send you `genzql.duckdb_extension`? Then you can skip the build. Start
[DuckDB v2.0.1](https://duckdb.org/docs/installation) with `duckdb -unsigned` and load it first:

```
LOAD './genzql.duckdb_extension';
```

Paste the queries above one by one, or run all of them with `.read showcase.sql`.

## Good to know

- `RESET current_dialect;` goes back to standard SQL. `SET`, `RESET` and `PRAGMA` work in every dialect.
- `SET current_dialect = 'genzql_unc';` accepts slang and standard SQL, also in the same query. Use it for `.tables`,
  `.schema`, `IMPORT DATABASE`, `query_table` and pragmas such as `PRAGMA table_info`: those run standard SQL
  themselves, so `genzql` tells them off too.
- Some slang needs quotes to be a name, such as `"mood"`, `"squad"`, `"tier"` and `"basic"`. The same goes for the
  ignored words, unless they are next to a dot.

## Development

`GEN=ninja make` builds everything and `make test` runs the tests in `test/sql`. The slang lives in one table in
`src/genzql_slang.cpp`: a new word is usually a new line there. `src/genzql_dialect.cpp` teaches it to every rule of
DuckDB's grammar, `src/genzql_tokenizer.cpp` handles the comments, the emojis and `6-7`, and `src/genzql_yassify.cpp`
translates standard SQL.

This repository is based on the [DuckDB extension template](https://github.com/duckdb/extension-template). See
`docs/UPDATING.md` for how to move to a new version of DuckDB.

Inspired by [cursed-lang](https://cursed-lang.org), the
[European Youth Portal](https://youth.europa.eu/get-involved/intercultural-understanding/gen-z-slang-words-and-phrases_en)
(yes, really) and Wikipedia's glossary of 2020s slang.
