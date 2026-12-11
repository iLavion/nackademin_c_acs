# Access Control System (ACS)

Terminal-based admin tool for a small door access system ig.

## Features

| Name               | Description                                                                                        |
| ------------------ | -------------------------------------------------------------------------------------------------- |
| Open door          | Door opens with a 5 second timer & a countdown (3 seconds didnt look good imo and its quite short) |
| List cards         | Auth screen showcases the cards                                                                    |
| Add/Remove cards   | Auth screen can add or remove cards                                                                |
| Grant/revoke cards | Cards can be granted or revoked authorization without a full deletion                              |
| Card scan sim      | Simple way to test a cards authorization or existence                                              |
| Card persistency   | Cards are stored as `cards.json` and restored on startup (its in the build/release folder)         |

## Requirements

| Requirement | Details                       |
| ----------- | ----------------------------- |
| OS          | Linux                         |
| Compiler    | C23 (GCC 14+ or Clang 18+)    |
| libuuid     | `<uuid/uuid.h>` (`-luuid`)    |
| cJSON       | `<cjson/cJSON.h>` (`-lcjson`) |

| Dependency | Arch/CachyOS      | Debian/Ubuntu  |
| ---------- | ----------------- | -------------- |
| libuuid    | `util-linux-libs` | `uuid-dev`     |
| cJSON      | `cjson`           | `libcjson-dev` |

```sh
# Arch/CachyOS
sudo pacman -S util-linux-libs cjson
# Debian/Ubuntu
sudo apt install uuid-dev libcjson-dev
```

## Build and run

Make

```sh
make run
```

xmake

```sh
# debug
xmake f -m debug -y
xmake build
xmake run

# release
xmake f -m release -y
xmake build
xmake run
```

## Controls

| Input             | Action         |
| ----------------- | -------------- |
| Arrow keys / WASD | Move selection |
| Enter / Space     | Select         |
| `q`               | Go back / quit |
| Text input        | Type text      |
| Backspace         | Edit text      |
| Enter             | Accept input   |
| Esc               | Cancel input   |

## Project structure

```
    include
    └── app.h
    src
    ├── acs
    │   ├── auth.c
    │   ├── cards.c
    │   └── menu.c
    ├── core
    │   ├── input.c
    │   └── ui.c
    ├── main.c
    └── platform
        └── posix.c
```

## Testing

| #   | Test                           | Result                                                        |
| --- | ------------------------------ | ------------------------------------------------------------- |
| 1   | Add a card                     | Appears under Authorization as `not authorized`               |
| 2   | Scan by name or UUID           | Red `card is not authorized`                                  |
| 3   | Grant authorization, then scan | Green `Access granted`                                        |
| 4   | Scan an unknown card           | Red `unknown card`                                            |
| 5   | Open the door                  | Green open status for 5 seconds, then closes                  |
| 6   | Restart the program            | Cards and authorization states persist                        |
| 7   | Exit the program               | Terminal and cursor are restored, would be annoying otherwise |
| 8   | Break a card in `cards.json`   | Menu warns & authorization lets you remove the malformed card |

Also check out the [TEST.md](./TEST.md) for the iterative process of testing and solving a bunch of stuff i had to do

## Repository

https://github.com/iLavion/nackademin_c_acs
