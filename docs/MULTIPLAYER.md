# Experimental Multiplayer

[A3.5-dev541](releases/A3.5-dev541.md) is a campaign alpha. Online joins and Practice remain unverified on this package.

The [prior releases](https://github.com/TheGh0stShip/RenegadeVita/releases) also focused on the single-player campaign.
The earlier Dev202 Vita3K run entered Practice, showed its original loading screen and
rendered `Skirmish00.mix` with brief movement input. Earlier native RenCorner
tests joined live maps, downloaded server packages, and completed a purchase
response in Vita3K. This is not a complete TT client, W3DHub launcher port, or
physical Vita acceptance. Original WWNet, Commando, Combat, and archive owners
remain in use. See [current evidence](../reports/MULTIPLAYER_COMPATIBILITY.md).

## Setting up a match

These instructions describe [internal dev560](../reports/DEV560_MATCH_LOADING.md). The [public dev541 package](releases/A3.5-dev541.md) predates these controls. The [dev555 hardware report](../reports/DEV555_SHARED_BOTS.md) covers the first matches with the shared AI.

1. For local play, open **Multiplayer Practice**. Set **Practice bots** with Left or Right and press Cross. After loading, use Left or Right to choose your team and Cross to confirm.
2. To host, open **Multiplay LAN → Host Game**. From **Start Game**, press Down to reach **Bot Count**. Tap Left or Right to change it. Left from zero wraps to the maximum. Press Cross to return to **Start Game**.
3. To choose the maps, press L from the bottom row of the Basic tab to open **Map Cycle**. Down enters the list. Left and Right switch lists, Cross adds or removes a map, and L or R moves the selected map through the rotation.
4. Start the match from **Start Game**. Other players on your local network can choose the game in their LAN browser. The host runs the added bots.

The count is the number of extra players. **Zero** keeps the AI supplied by the map. Practice and LAN remember their own settings until you quit. The maximum is 24, subject to space for human players. Start with four for a lighter match or eight to see both teams make purchases and send out vehicles. At 24, expect a drop in frame rate.

In [dev557](../reports/DEV557_BOT_DRIVERS.md), bots can change class, order vehicles and use them while moving. To order a vehicle they need credits, a working factory and access to a purchase terminal. The first harvester can keep the factory busy. Vehicles give friendly harvesters space to return to the refinery. Busy exits can still back up.

**Rejoining after a map change** worked on a [PS TV host in dev558](../reports/DEV558_LAN_AND_ACTIVITY.md) and a [Vita host in dev559](../reports/DEV559_CAMPAIGN_LOADING.md). The client left Walls, waited for Field and joined again with eight bots still playing. The host keeps the human limit in the server file. Increasing it beyond the slots allocated when you started the server requires a fresh match. On dev557, starting a fresh match also clears a false “game is full” after rotation.

See [team radio commands](CONTROLS.md#team-commands-for-added-bots-in-dev556) and [TT script support](../reports/TT_PATCH_INTEGRATION.md). A TT-patched PC joined a [dev550 LAN test](../reports/DEV550_LAN_JOIN.md). Stock PC compatibility in both hosting directions still needs testing.

## Internet server requirements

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
