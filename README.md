# Munir Chowdhury

**মুনীর চৌধুরী · ১৪ ডিসেম্বর ১৯৭১**

A twenty-second tribute to Munir Chowdhury and the intellectuals killed during Bangladesh’s 1971 Liberation War against Pakistan, made for **শহীদ বুদ্ধিজীবী দিবস — Martyred Intellectuals Day**.

![মুনীর চৌধুরী — memorial animation preview](assets/preview.gif)

## 14 December 1971

In 1971, Bangladesh fought for independence from Pakistan. The Pakistani military was supported by local collaborator forces including the [**Razakars (Rajakar / রাজাকার)**](https://en.banglapedia.org/index.php?title=Razakar), [**Al-Badr (আল-বদর)**](https://en.banglapedia.org/index.php?title=Al-Badr) and [**Al-Shams (আল-শামস)**](https://en.banglapedia.org/index.php?title=Al-Shams), as well as the [**Peace Committees (Shanti Committee / শান্তি কমিটি)**](https://en.banglapedia.org/index.php?title=Peace_Committee).

On **14 December**, just two days before victory on **16 December**, the Pakistani military and its local collaborators, particularly Al-Badr, targeted Bengali intellectuals for abduction and murder. Teachers, writers, doctors and journalists were taken from their homes. Bangladesh observes 14 December in memory of the intellectuals killed during the war. [Historical account — Prothom Alo](https://en.prothomalo.com/bangladesh/nqzc83gys3)

Munir Chowdhury was a playwright, teacher at the University of Dhaka and participant in the Bangla Language Movement. He wrote **কবর** (*The Grave*) while imprisoned in 1953 and developed the **Munier Optima** Bangla typewriter keyboard in 1965. [Biography — Banglapedia](https://en.banglapedia.org/index.php?title=Chowdhury,_Munier)

On 14 December, Al-Badr members took him from his family home in Dhaka. He never returned. [Family account — The Daily Star](https://www.thedailystar.net/ds/slow-reads-special/news/spirit-shaheed-munier-chowdhury-4057541)

## Two sound versions

The same film has two soundtracks, each connected to his life:

- **Typewriter** — an Optima typewriter recording honours his work on the Munier Optima keyboard and his contribution to writing in Bangla.
- **Door knocks** — a remembrance of the knock at his family’s door before his abduction, described by his sister Rahela in the family account above.

## Made with code

Generated frame by frame in **C++17**, with macOS CoreText for Bangla typography and FFmpeg for audio mixing and video encoding. Both versions are twenty-second, 1080 × 1920 MP4s at 30 fps: nineteen seconds of moving letters followed by a one-second memorial card. The sound patterns repeat through the extended animation; the card remains silent.

To render on macOS, install Xcode Command Line Tools and FFmpeg with `libx264`, and enable Kohinoor Bangla, November Bangla Traditional and Tiro Bangla. The door-knock version also needs Python 3 and iMovie’s `Door Knock.mp3`.

```sh
make typewriter  # outputs/Munier-Typewriter.mp4
make knocks      # outputs/Munier-Door-Knocks.mp4
```

Run `make` to build both. To use a different location for the knock effect, run `make -B knocks KNOCK_FILE="/path/to/Door Knock.mp3"`.
