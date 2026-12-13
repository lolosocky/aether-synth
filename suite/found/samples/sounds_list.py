# id | name | category | kind (shot, long, loop)
LIST = """0193|Coins|Foley|shot
0339|Coin in Cup|Foley|shot
2697|Coin Spin|Foley|long
0320|Glass Door Knock|Foley|shot
1501|Door Slam|Foley|shot
3211|Creaking Door|Foley|long
3442|Electric Lock|Foley|shot
0274|Wine Stopper|Foley|shot
0648|Champagne Cork|Foley|shot
1299|Twig Snap|Foley|shot
0362|Page Turn|Foley|shot
0018|Paper Tear|Foley|shot
2821|Camera Shutter|Foley|shot
2816|Clock Tick|Foley|loop
2814|Alarm Clock Ring|Foley|long
2841|Typewriter|Foley|long
2844|Typewriter Bell|Foley|shot
0270|Zipper|Foley|shot
0004|Match Strike|Foley|long
2425|Keys and Lock|Foley|long
1335|Glass Cheers|Foley|shot
1121|Glass Ornament Break|Foley|shot
1643|Plate Smash|Foley|shot
1267|Wooden Drawer|Foley|shot
0321|Light Switch|Foley|shot
3216|Gravel Steps|Foley|long
2376|Microwave|Kitchen|loop
1351|Whistling Kettle|Kitchen|long
0660|Kettle Boil|Kitchen|loop
0144|Frying Pan|Kitchen|loop
3312|Hot Water Pour|Kitchen|long
1933|Beer Pour|Kitchen|long
1244|Straw Slurp|Kitchen|shot
3560|Airlock Bubbles|Kitchen|loop
1529|Small Splash|Kitchen|shot
1384|Water Drops|Kitchen|loop
2610|Toilet Flush|Kitchen|long
0740|Rain and Thunder|Nature|loop
1297|Rain on Windshield|Nature|loop
3115|Thunder|Nature|long
0146|Strong Wind|Nature|loop
0155|Whistling Wind|Nature|loop
2565|Beach Waves|Nature|loop
2754|Mountain Stream|Nature|loop
0219|Small Waterfall|Nature|loop
2857|Fireplace|Nature|loop
0987|Brush Fire|Nature|loop
1779|Cicadas|Nature|loop
1470|Night Insects|Nature|loop
0999|Dawn Chorus|Nature|loop
3503|Blackbird|Animals|long
1764|Tawny Owl|Animals|long
0956|Crows|Animals|long
0440|Rooster|Animals|long
0976|Hen|Animals|long
0546|Cow|Animals|long
2343|Sheep|Animals|long
0279|Goat|Animals|long
0863|Horse Neigh|Animals|long
2954|Dog Bark|Animals|shot
1890|Cat Meow|Animals|shot
1010|Cat Purr|Animals|loop
0998|Frogs|Animals|loop
1000|Bumblebee|Animals|loop
1551|Donkey|Animals|long
3617|Sika Deer|Animals|long
0261|Ocean Liner Horn|City|long
0258|Car Horn|City|shot
1832|Air Horn|City|long
0291|Car Engine|City|loop
2369|Tire Screech|City|long
1298|Reverse Beeper|City|loop
3018|Steam Locomotive|City|loop
2847|Train Horn|City|long
3374|Tram Pass|City|long
0092|Paris Metro|City|loop
3008|Airplane Pass|City|long
0263|Helicopter|City|loop
3515|Crowd|City|loop
2363|Applause|City|loop
2728|Outdoor Market|City|loop
0831|Fireworks|City|long
0552|Jackhammer|Machines|loop
0707|Chainsaw|Machines|loop
0005|Hammer and Nail|Machines|long
3589|Anvil|Machines|shot
3553|Adding Machine|Machines|long
0158|Dial-up Modem|Machines|long
0001|Rotary Dial|Machines|long
0253|Phone Ring|Machines|long
2365|Doorbell|Machines|long
1417|Cash Register Beep|Machines|shot
1920|Sonar|Machines|long
0312|Crackling Radio|Machines|loop
2868|Vinyl Scratch|Machines|shot
3411|Evacuation Alarm|Machines|loop
0243|Heartbeat|Human|loop
1406|Yawn|Human|long
0488|Cough|Human|shot
0178|Kisses|Human|long"""
SOUNDS=[dict(zip(['id','name','cat','kind'],l.split('|'))) for l in LIST.splitlines()]
