WoWRevived relay server (wowrelay)
==================================

The network game can connect two players directly (one of them forwards a port on their router), or through a
relay server, so that neither has to. Both players' games connect out to the relay; the host is given a short code
(four letters and digits) to pass to the other player, who joins with it, or picks the game from the relay's list.
From then on the relay passes each player's messages to the other unchanged. It runs none of the game.

Running one
-----------

    wowrelay [--port 29899] [--max-clients 512]

It needs nothing else: no game files, no window. It runs on Windows, Linux and macOS, at home or on a small server.
Let the port in (TCP 29899 by default) through the firewall and, at home, forward it on the router to the machine
running it. It writes a line for each connection, game and pairing to the console.

Players point their game at it in Start Network Game or Join Network Campaign (Connection: through a relay, then
the relay's address), which keeps it in WoWRevived.ini as

    [Multiplayer]
    Relay=1
    Relay server=relay.example.org:29899

A player's game that says nothing for 15 seconds is dropped (the game sends a keep-alive each second), and the other
player told.

What it can't do
----------------

The relay only carries messages. The two games still compute the match each on its own, so the things that can put
two games out of step (different versions of the engine, or, rarely, different systems: see README-MULTIPLAYER.txt)
are the same through a relay as directly.
