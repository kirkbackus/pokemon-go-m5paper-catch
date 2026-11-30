# Project website

The [Paper Catch website](https://kirkbackus.github.io/pokemon-go-m5paper-catch/)
uses plain HTML, CSS, and JavaScript. It has no build step or package dependencies.

- `index.html`: project introduction, controls, setup instructions, and guide links.
- `site/styles.css`: responsive layout and styles.
- `site/main.js`: USB port examples and command copying.
- `assets/brand/` and `docs/images/`: shared logo and firmware preview assets.

## Preview

From the repository root, run `python -m http.server 8000 --bind 127.0.0.1`.
Open `http://127.0.0.1:8000/` and stop the server with Ctrl+C when finished.

Check narrow and wide layouts, controls, port examples, command copying, and links.
The firmware screen shows example data; label it as such when replacing the image.
Keep version numbers, commands, and button behavior consistent with the README.

## Publishing

GitHub Pages publishes the `main` branch from `/` in repository Settings / Pages.
The root `.nojekyll` file enables direct static publishing.
Push changes to `main` and check the Pages deployment before sharing the update.
Use relative local asset paths so the site works under the repository URL prefix.
