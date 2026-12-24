# Goodrock

[Українська](README.md) | **English**

A Minecraft Bedrock server core written from scratch in C++23. Work in progress.

## What already works
- players join over NetherNet (WebRTC), protocol 1.26.60
- terrain generation
- breaking and placing blocks, creative menu
- world saving in RocksDB
- mobs on EnTT, chat

## Building
You need Windows, MSVC and [xmake](https://xmake.io).

```
xmake f -m release
xmake build server
xmake run server
```

The first build takes a while because RocksDB is compiled from source.

This is an unofficial project, not affiliated with Mojang or Microsoft.

## License
[MIT](LICENSE)
