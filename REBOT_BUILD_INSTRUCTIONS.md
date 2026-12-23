# Building the Windows preview

This source checkout targets Windows x64 with MSVC, a Windows SDK, Python 3.10+, SCons 4.4+, .NET SDK compatible with net10.0 and the .NET 10 runtime. Use the [managed build sequence](REBOT_CSHARP.md#rebuild-and-verify) in the repository root. The development setup omits Direct3D 12, ANGLE and AccessKit SDKs. No Windows redistributable or clean installation has been certified.
