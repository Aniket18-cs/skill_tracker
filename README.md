# Skill Tracker (C++17)

A dependency-free skill tracker. The HTTP server, REST API, file storage and
even the web page (embedded in `ui.h`) are all C++. Nothing to install except a compiler.

## Run
    make run                 # Linux / macOS, then open http://localhost:8080
    ./skilltracker 9000      # use another port

Windows (MinGW): `g++ -std=c++17 -O2 -o skilltracker.exe main.cpp -lws2_32`
(or use WSL and `make run`).

The server listens on 127.0.0.1 only, so it is never exposed to your network.
Data is saved in `skills.db` (plain text) next to the binary.

## Features
- Add Skill and View Skills, each with a category and a target in hours
- Add Topic and View Topics under each skill
- Update status of a topic: Not started, In progress, Done
- Search skill (by skill, category or topic name)
- Show Progress: hours vs goal, topics done, streak, 14-day chart
- Save data button (changes are also saved automatically)
- Log sessions (+15/+30/+60 or custom minutes with a note)
- Progress bar, level (Novice to Expert), last practiced date
- Practice streak, last-7-days total, 14-day activity chart
- CSV export at /api/export.csv

## API
    GET    /api/skills                  list skills with stats
    POST   /api/skills                  {"name","category","targetHours"}
    GET    /api/skills?q=text           search skills and topics
    POST   /api/skills/{id}/topics      {"name"}
    POST   /api/skills/{id}/topics/{t}  {"status"}   DELETE removes the topic
    POST   /api/save
    POST   /api/skills/{id}/logs        {"minutes","note","date"?}   (date = YYYY-MM-DD)
    DELETE /api/skills/{id}
    GET    /api/stats                   totals, streak, last 14 days
    GET    /api/export.csv

## Files
    main.cpp   socket HTTP server, router, JSON helpers, Store (persistence + stats)
    ui.h       the front end, embedded as raw string literals
    Makefile
