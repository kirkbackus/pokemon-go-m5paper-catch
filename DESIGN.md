---
name: Paper Catch
description: Paper, ink, and the colors of the physical controls.
colors:
  paper: "#f6f1e7"
  sheet: "#fff9ee"
  ink: "#202b29"
  muted: "#55615a"
  red: "#b83d30"
  red-field: "#c64234"
  red-hover: "#a4352a"
  line: "#d0cbbc"
  green: "#316747"
  blue: "#4354a4"
  yellow: "#f2d65b"
  controls-ground: "#e8ece4"
  controls-line: "#bec8bb"
  white: "#ffffff"
typography:
  display:
    fontFamily: '"Liberation Sans", Arial, sans-serif'
    fontSize: "clamp(3.5rem, 6.6vw, 6rem)"
    fontWeight: 600
    lineHeight: 1.08
    letterSpacing: "-.035em"
  headline:
    fontFamily: '"Liberation Sans", Arial, sans-serif'
    fontSize: "clamp(2.1rem, 3.5vw, 3.375rem)"
    fontWeight: 600
    lineHeight: 1.08
    letterSpacing: "-.035em"
  title:
    fontFamily: '"Liberation Sans", Arial, sans-serif'
    fontSize: "1.375rem"
    fontWeight: 600
    lineHeight: 1.08
    letterSpacing: "-.015em"
  body:
    fontFamily: '"Liberation Sans", Arial, sans-serif'
    fontSize: "1.0625rem"
    fontWeight: 400
    lineHeight: 1.55
  label:
    fontFamily: '"Liberation Sans", Arial, sans-serif'
    fontSize: ".875rem"
    fontWeight: 400
    lineHeight: 1.55
  code:
    fontFamily: 'Consolas, "Liberation Mono", monospace'
    fontSize: ".9375rem"
    lineHeight: 1.8
rounded:
  control: ".25rem"
  button: ".375rem"
  panel: ".5rem"
  preview: "1rem"
  circle: "50%"
spacing:
  small: ".75rem"
  medium: "1rem"
  large: "1.5rem"
  gap: "2.5rem"
  section: "6.5rem"
components:
  button-primary:
    backgroundColor: "{colors.red}"
    textColor: "{colors.white}"
    rounded: "{rounded.button}"
    padding: ".85rem 1.5rem"
  button-primary-hover:
    backgroundColor: "{colors.red-hover}"
  button-light:
    backgroundColor: "{colors.sheet}"
    textColor: "{colors.ink}"
    rounded: "{rounded.button}"
    padding: ".85rem 1.5rem"
  button-light-hover:
    backgroundColor: "{colors.yellow}"
  copy-button:
    backgroundColor: "transparent"
    textColor: "{colors.sheet}"
    rounded: "{rounded.control}"
    padding: ".35rem .7rem"
  platform-select:
    backgroundColor: "{colors.paper}"
    textColor: "{colors.ink}"
    rounded: "{rounded.control}"
    padding: ".5rem 2rem .5rem .7rem"
  code-panel:
    backgroundColor: "{colors.ink}"
    textColor: "{colors.sheet}"
    rounded: "{rounded.panel}"
  control-marker:
    textColor: "{colors.white}"
    rounded: "{rounded.circle}"
    size: "2.75rem"
---

# Design System: Paper Catch

## Overview

**Creative North Star: "Paper and physical controls"**

Warm paper, charcoal ink, and clear sans-serif type connect the website to the approved folded-paper/catch-ball identity. Generous spacing and ruled information rows give technical instructions a calm, practical rhythm. Physical-control colors retain their meanings across explanations.

**Key Characteristics:**
- Warm, light surfaces with dark, readable text.
- Catch red for emphasis and actions; green, blue, and yellow for hardware meanings.
- Flat information structures with selective depth for a device preview.

## Colors

The frontmatter records website colors from `site/styles.css`; approved logo artwork remains authoritative within its assets.

### Primary
- **Catch red:** primary actions, emphasized type, text-link accents, and light-surface focus rings. Red-hover supplies its darker action state; red-field supports the current device illustration.

### Secondary
- **Control green:** catch control and successful copy feedback.
- **Control blue:** spin control.
- **Control yellow:** totals control, text selection, an explanatory band, and focus on dark surfaces. Use ink text on yellow.

### Neutral
- **Paper / sheet:** warm page ground and light content on dark panels.
- **Ink / muted:** primary text and supporting explanations.
- **Line:** dividers that organize lists without boxing every item.
- **Controls ground / controls line:** the pale green control section and its ruled disclosures.
- **White:** primary-button text and the preview frame.

## Typography

Liberation Sans is bundled locally at regular weight, with Arial and sans-serif fallbacks. The browser synthesizes the observed semibold hierarchy. Display and headline roles use tight tracking and balanced wrapping; supporting copy uses normal tracking. The code role describes terminal blocks; inline code is smaller relative to surrounding text.

Paragraphs stop at 67 characters; section introductions are narrower. Supporting prose frequently uses 1rem. At the 1000px breakpoint, the display clamp becomes `clamp(3.5rem, 7.2vw, 5.25rem)`; at 720px it becomes `clamp(3.6rem, 12.4vw, 5.25rem)`, with headlines at `clamp(2.125rem, 7.6vw, 3.1rem)`.

## Layout

Content is centered within a 75rem maximum width. Fluid side gutters use `clamp(1.25rem, 4.5vw, 4rem)` and become 1.5rem at 720px. Major information sections pair an introduction with detail; their column proportions vary with content. Large screens use broad section intervals and 4–5rem column gaps, with gaps reducing at 1000px.

At 720px, paired sections and guide rows become a single column, section intervals tighten, navigation wraps to a separate row, and the setup introduction stops sticking. Terminal content scrolls horizontally. These are implemented responsive patterns, not a requirement that every future surface use paired columns. The homepage preview arrangement belongs to `.impeccable/surfaces/index-html.md`.

## Elevation & Depth

Information is flat, separated by rules and contrasting color fields. The device preview alone uses a soft tinted shadow (`0 1.25rem 3rem #62251f45`) and a slight rotation. This treatment presents the image as an object; it does not establish a shadow for ordinary containers.

## Shapes

Controls use modest corner rounding; command panels are slightly softer. Circular letter markers identify physical buttons. Content lists remain open and ruled. Preserve the approved logo's folded-paper geometry through the existing assets.

## Components

- **Action links:** semibold, compact rounded rectangles with a 3.25rem minimum height. The primary variant darkens on hover; the light variant turns yellow. Text links use red underline accents and turn red on hover.
- **Navigation:** quiet muted links with generous vertical hit areas, darker underlined hover states, and a wrapped mobile row. The source link has a persistent bottom rule.
- **Control disclosures:** native details/summary rows, colored letter markers, descriptive labels, and a CSS plus that becomes a minus when open. Green is the summary hover color. Current hardware disclosures share a group name.
- **Command panels:** dark surfaces with a ruled toolbar, scrollable monospace commands, and outlined copy buttons. Copy hover reverses to sheet; disabled state fades while waiting. Copy confirmation is announced in a polite status region, and failed copying selects the command for keyboard copying.
- **Platform select:** a labeled native select with a custom CSS chevron. Selection updates the example command and port hint together. JavaScript reveals this control and copy actions only when enhancement is available.
- **Guide rows:** linked titles and short muted descriptions separated by top rules; hover emphasizes and underlines the title.

Interactive elements use a visible 3px focus outline with a 5px offset, switching to yellow on dark surfaces. Action-color transitions last .18s; disclosure rotation lasts .22s with the shared easing curve. Reduced-motion preference disables transitions, animation, and smooth scrolling.

## Do's and Don'ts

### Do:
- **Do** reuse the approved logo assets and the local Liberation Sans font.
- **Do** retain the physical controls' green, blue, and yellow meanings alongside text labels.
- **Do** use rules, spacing, and type hierarchy to organize technical information.
- **Do** keep focus visible and preserve reduced-motion behavior.

### Don't:
- **Don't** apply the preview's rotation and shadow to ordinary information rows.
- **Don't** rely on color alone to identify a physical control.
- **Don't** replace approved artwork with newly generated imagery.
