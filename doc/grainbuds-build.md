# Grainbuds Build Notes

- **Always use out-of-source (shadow) build** — do NOT run qmake/make inside the source tree.
- Build in a separate folder to keep the source directory clean:
  ```bash
  mkdir -p /home/mike/gitlab/build-grainbuds-Desktop-Debug
  cd /home/mike/gitlab/build-grainbuds-Desktop-Debug
  qmake /home/mike/gitlab/grainbuds/grainbuds.pro
  make
  ```
- This matches Qt Creator's default shadow build behavior.
