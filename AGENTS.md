# Code style

- In new code, use enclosing braces for control-flow bodies in languages that use braces as block delimiters. Include single-statement `if`, `else`, `for`, `while`, and `do` bodies.

# Changelog

- Include the seven-character main-branch commit SHA used as the game image tag for each new image-related changelog entry. Before the merge SHA is known, mark the version as pending; replace it with the actual merge SHA after merge instead of using a branch SHA or guessing. Identify changes that have no corresponding image separately.
- Add an indented `* Player:` entry beneath the corresponding image-related changelog item, including an item marked `Version pending`, only when the change is useful for players to know; these entries are used for in-game deployment notes.
- For any change marked `Version pending`, update it with the short SHA the change corresponds to.
