# improvements after testing

stuff i changed after testing & why ig:

| #   | before                                                 | change                                                                  | why                                                           |
| --- | ------------------------------------------------------ | ----------------------------------------------------------------------- | ------------------------------------------------------------- |
| 1   | Fixed number of cards                                  | List grows when needed & memory is freed on exit                        | No card limit                                                 |
| 2   | A failed save was ignored                              | Save to a temp file first & swap it in. undo the change if saving fails | No half-written file & memory/file stay in sync               |
| 3   | Bad entries were dropped without notice                | Bad entries now show as `[malformed card #N]` & can be removed          | You can see them & clean them up. they never get saved either |
| 4   | Warnings got printed then wiped when the screen redrew | One yellow warning in the menu                                          | You actually see it now                                       |
| 5   | Add/Change/Remove didn't report a failed save          | Show a message & wait for enter                                         | Couldn't know it wasn't saved                                 |
| 6   | `scanf` could leave input behind                       | Length-limited input with backspace & esc                               | No leftover input & no huge names                             |
| 7   | Card selection broke past 255 cards                    | Works with any list size                                                | No overflow or stuck selectionn                               |
| 8   | No visible door timer                                  | Countdown `OPEN [2.4s]`, duration in one place                          | Clear state & easy to tweak                                   |
| 9   | A read or memory failure was silent                    | One menu message                                                        | Failures show up now                                          |

> Tested with broken `cards.json`, bad/duplicate entries, a read-only save folder, going from 4 to 8 cards, & empty / really long names so i belive i've covered pretty much everything important
