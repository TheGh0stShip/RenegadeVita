# Experimental Multiplayer

The [A3.5-dev433 prerelease](releases/A3.5-dev433.md) reports campaign tests only. Online joins and Practice remain unverified on that package.

[A3.5-dev419](releases/A3.5-dev419.md) is the public campaign build. Its handheld startup test ended at the main menu. Online play and Practice need separate verification on this build.
The earlier Dev202 Vita3K run entered Practice, showed its original loading screen and
rendered `Skirmish00.mix` with brief movement input. Earlier native RenCorner
tests joined live maps, downloaded server packages, and completed a purchase
response in Vita3K. This is not a complete TT client, W3DHub launcher port, or
physical Vita acceptance. Original WWNet, Commando, Combat, and archive owners
remain in use. See [current evidence](../reports/MULTIPLAYER_COMPATIBILITY.md).

## Requirements

- The [full-port VPK and complete retail data](INSTALLING.md), not the tutorial subset.
- Internet access and storage for the server's required packages. The tested
  City_U1 session downloaded five packages totalling approximately 320 MB;
  other maps and server revisions can require different packages and space.
- A valid privately provisioned retail identity, and a trusted PEM CA bundle.
  Neither is supplied with the VPK. Do not share serials or generated identities.

## Private Setup

Run the local helper; it prompts without echoing the retail serial:

```sh
python3 tools/configure_client_identity.py --output /private/path/tt-identity-v1.txt
```

Place that file and a current trusted PEM CA bundle named `cacert.pem` under
`ux0:data/renegade/user/config/`. TLS certificate and hostname verification stay
enabled. On Linux, the maintained system bundle is commonly
`/etc/ssl/certs/ca-certificates.crt`; obtain it from your trusted OS installation,
not an unknown download. Keep identity files out of screenshots, logs and Git.

Back up any existing title installation and user settings before installing a
development candidate. Do not overwrite saves or the retail data tree.

## Server browser in dev330

Choose **Multiplayer → Internet** to load the [W3D Hub directory](https://gsh.w3dhub.com/listings/getAll/v2?statusLevel=1).
The Vita requests summary data for the list. It displays Renegade servers,
maps and remaining time. Use **Refresh** to request a new list. Select a
server and choose **Join** to review its TT address. Confirm **OK** to try
the connection. Back out to cancel before connecting.

The directory needs the trusted CA bundle above. Browsing does not require
a retail identity. A listing does not guarantee compatible server scripts,
available slots, a successful TT handshake or support for a particular map.
The Vita uses its native TT client and TTFS. Do not install Windows patch
DLLs or the W3D Hub launcher in the Vita retail directory.

## Direct IP in the multiplayer menu

Choose **Direct IP** from the browser. Through dev329, **Multiplayer →
Internet** opens **Direct IP** directly. Enter a server
address. Earlier builds through dev328 can incorrectly display the LAN
nickname warning here. A nickname leaves OK disabled.

| Format | Example | Client |
| --- | --- | --- |
| IPv4 | `192.0.2.10` | Legacy, default port 4848 |
| IPv4 with port | `192.0.2.10:5001` | Legacy |
| TT with port | `tt://192.0.2.10:5001` | Experimental TT |

These are documentation addresses. Substitute the server's IPv4 address and
port. From dev329, accepting a valid address on the Vita keyboard focuses
**OK**. Press **X** on OK to request a connection. The separate LAN name
collision dialog still expects a nickname.

## One-Shot Direct Entry

For the historical RenCorner target used in the Vita3K tests, create
`ux0:data/renegade/user/config/direct-ip-launch-v1.txt` containing this line,
including a final newline:

```text
tt://51.222.10.72:5001
```

Launch the title. The request is consumed; later launches without a request use
the ordinary frontend. The experimental client requests the name `PS Vita`.
The observed public server list displayed `PSVita`; exact-name handling is not
yet established. This is direct IP, not dependence on the retired GameSpy service.

The server selects its current map. Packages download into
`ux0:data/renegade/cache/ttfs/`, are validated, then mounted through original
archive factories. Do not copy downloaded server assets into the source tree,
release package, or retail installation. Do not redistribute them.

## Current Limits

Dev195 verified joining, rendering, bounded movement and session teardown on
City_U1. Dev200 rendered the original purchase dialog on Glacier and received a
successful server purchase response. Dev201 joined Skatepark after the server
rotated; its player-name text fix and Glacier ice-texture fallback still need
matching visual checks. Dev202's Practice loading and spawn now have bounded
Vita3K visual evidence; complete bot behavior, objectives, purchases,
death/respawn and transitions still need testing. Full online combat, vehicles,
chat, round transitions and stable long-session behavior remain unaccepted.

For failures, retain the candidate-matched runtime log locally. Share only a
reviewed excerpt identifying the failing stage; remove credentials, identity
material and other players' records. A successful join is not a full campaign,
multiplayer, performance, or physical Vita acceptance result.
