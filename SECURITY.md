# Security policy

## Report a vulnerability privately

If you think Stack could expose someone's voice or allow an unintended participant to join a call, please tell me privately. Keep the details out of public issues, comments and pull requests.

1. Open the [Stack-RTC Security tab](https://github.com/HuyN2105/Stack-RTC/security) and select **Report a vulnerability** if the option is available.
2. If the option is missing, email me at [huyn.dev.2105@gmail.com](mailto:huyn.dev.2105@gmail.com) with the subject `Stack-RTC security report`.

Please include the build or commit you tested, your Windows version, what happened and who could be affected. A short description of the room setup and the steps you took on your own devices helps me reproduce the problem. Use names like P1 and P2 and remove private addresses, credentials and personal details from logs. Please leave out voice recordings.

I maintain Stack as a personal project and review reports as time allows. I may ask for more details through the same private channel. Please give me time to investigate and coordinate a fix with you before sharing the details publicly.

## Supported builds

I prioritize fixes for the latest Windows prototype on [`main`](https://github.com/HuyN2105/Stack-RTC/tree/main). If you found a problem in an older build, please include its version or commit if you know it. I welcome reports even if you cannot reproduce the issue on the latest build.

## Current privacy limits

Stack's LAN prototype uses UDP to relay Opus audio. The host accepts joins without authentication, and voice traffic is unencrypted. Anyone who can reach the host can attempt to join. Display names identify speakers in the room but do not verify identity.

Use Stack on a trusted network for conversations you are comfortable sharing with everyone who can join. On a shared network such as an internet café, assume others may be able to listen.

For ordinary bugs and feature requests, use the [public issue forms](https://github.com/HuyN2105/Stack-RTC/issues/new/choose).
