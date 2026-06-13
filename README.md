# MIDI Zine


The lua code and repl is based on monome's [iii](https://monome.org/docs/iii/) and the DIY [neotrellis monome compatible grid](https://github.com/okyeron/neotrellis-monome).

# Build

```bash
mkdir -p build
cmake -B./build -DPICO_BOARD=pico2_w -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
```

If you are using *clangd* then:

```bash
cp ./build/compile_commands.json .

# TODO

- [ ] repl support (initially just functionality to upload lua code)
- [ ] QUIK functionlity for Button, Pot, etc. 
- [ ] 

```
