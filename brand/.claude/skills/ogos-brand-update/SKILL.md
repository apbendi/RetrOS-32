---
name: ogos-brand-update
description: Use when the operator gives feedback on OgOs brand work (the guide, assets, examples, or new designs and options), or asks to change the brand's rules, colors, type, themes or tools. Distills the feedback into brand/GUIDE.md's rules and recommendations, updates the tools and the assets to match, rebuilds and verifies.
---

# Updating the OgOs brand kit

The kit changes only through the operator's decisions. Their feedback isn't logged or quoted anywhere. It's distilled into the kit, so `GUIDE.md` always reads as one current set of rules and recommendations, and the tools and assets follow it. Paths below are relative to `brand/`.

## 1. Work out what each point means

Read all the feedback, and the guide sections it touches, before changing anything. For each point, work out three things.

**What it's about:** one piece (an asset, an example, a design option), or a quality that runs across pieces.

**How firm it is:**
- **A firm call,** like "drop", "never", "always" or a plain dislike, becomes a rule, or a line on "Do and don't".
- **A preference,** like "I like", "could work for" or "not my default", becomes a recommendation, worded as one: "prefer", "works well for", "use sparingly".
- **A reaction to one piece** may change only that piece.

**The principle behind it.** Generalize from the instance to the kind of thing it's about, so the guide covers the next piece too, not just this one. A pointer on one icon is about dressing the mark in interface chrome; a platform under one isometric monitor is about objects standing on their own. But don't generalize further than the operator went: liking something doesn't make it mandatory, and disliking one font doesn't retire a whole style.

Ask the operator before acting on anything ambiguous, like a reference to a piece that doesn't match what they describe, or anything that contradicts the guide as it stands. Quote the current rule when you ask.

## 2. Work it into the kit

Each point lands in one or more of these:
- **The guide:** a GUIDE.md section. Put the rule or recommendation where a reader would look for it, merged with what's already there.
  - **Dislikes** usually earn a line on "Do and don't", phrased generally, and describing the mistake well enough to recognize it.
  - **Taste that runs across pieces** goes in "Principles".
  - **Things the operator drops,** like a typeface or a construction, become plain don'ts on "Do and don't", named so they aren't reinvented. Don't say they were ever part of the kit.
  - **Points the operator leaves open** go in "Outside the kit", with the default to use.
- **The to-do list:** an item in `TODO.md` that the change settles comes out of it.
- **A drawing:** a function in `tools/lib/`. A theme's pieces, a face's glyphs, the palette in `core.mjs`.
- **An asset:** an entry in `tools/catalog.mjs`, added, changed or removed.
- **An example:** `examples/*.mjs`.
- **A figure:** `tools/figures.mjs` (palette, type, anatomy, do's and don'ts).
- **Nothing:** the kit already says it, or the point was about a piece outside the kit. Say so in the report.

**How the guide is written:**
- **Untensed, in its own voice.** Say how things are, never how they got that way: no quotes, no "the operator said", no dates or rounds, and no "moved", "retired", "now", "no longer", "new", "old", "yet" or "for now". A reader learns what's on brand, not the kit's history. The same goes for the rest of the kit's text: the README, the skills, the catalog's descriptions and code comments.
- **With reasons where they're needed.** When a rule could look arbitrary, give its reason in a few words beside it. The reason is what lets someone apply the rule to a case it doesn't name.
- **Self-contained.** Point only at things in `brand/`. Design options, explorations and anything else shown during a conversation aren't kept, so don't cite them by name or number: say what they showed.
- **Tight.** When a new rule replaces, contradicts or generalizes an old one, rewrite the old one rather than keeping both. The checklist and the create and review skills repeat some rules: update them too.

## 3. Make the changes

- **Change the source, never the output.** `assets/`, `index.html`, `examples/*.svg` and `*.png`, and `tools/lib/jost-glyphs.mjs` are generated.
- **Keep the guide honest.** If a function's behavior changes, check every GUIDE.md and `tools/README.md` passage that describes it.
- **New colors** go in `PALETTE` (or `RAMPS`) in `tools/lib/core.mjs`, with a role. Then update the guide's color table and contrast table, and `figures.mjs`'s role names.
- **New glyphs** go in `tools/lib/faces/*.mjs`, with exactly the face's `height` rows. Render a specimen and look at it.
- **A new theme** gets:
  - its drawing functions in `tools/lib/<theme>.mjs`, exported from `index.mjs`;
  - catalog entries with their own section, plus a `SECTIONS` entry;
  - at least one example;
  - a section in GUIDE.md's "Themes" with pieces, construction, type, grounds and what to avoid;
  - a mention in the create and review skills if it needs special handling.

## 4. Rebuild and verify

```sh
npm run build    # node tools/build.mjs: SVGs, PNGs, favicon, manifest, index.html
npm run check    # node tools/check.mjs: the whole kit, palette and type rules
```

Both must finish without errors, and check must report 0 failed.

Then look at every piece you changed: render it, or screenshot `index.html`, and read the PNGs. Compare them with what the operator asked for.

Check `git status`, too: every changed generated file should follow from a source change. Rebuilds are deterministic, so unexplained diffs mean something drifted.

## 5. Report

Tell the operator, in the conversation:
- **how you read each point, and what it became:** the rule or recommendation as the guide now words it, or the change to a piece, and where it is (a guide section, a function, an asset). This is the only place your reading of their words is laid out, so make a misreading easy to spot;
- where to look (gallery sections, file paths);
- anything you didn't do, and the questions you need answered.

Don't commit unless asked; when asked, show a draft message first.
