"""Supplements for language packs dating from older versions of the events.
Indices refer to events.json fields, independently of the order of visible choices.
"""
def patch(code,data):
    def set_fields(key,name='',texts=None,opts=None):
        page=data[key]
        if name:page['NAME']=name
        for tag,v in [('DESCRIPTIONS',texts),('OPTIONS',opts)]:
            if isinstance(v,str):page[tag]=v.split('|')
            elif v:
                for i,s in v.items():page[tag][i]=s
    if code=='dut':
        set_fields('Falling',opts={8:'[Landen]'})
        set_fields("N'loth",opts={2:'[Vertrek]'})
        set_fields('Designer',opts={7:'#gVerbeter #g'})
    if code=='ptb':
        set_fields('Beggar',opts={6:'Escolha uma carta para remover.'})
        set_fields('Golden Wing',opts={8:'[Continuar]'})
    if code=='ind':
        set_fields('SensoryStone',opts={5:'[Sentuh]'})
        set_fields('Golden Idol',opts={4:' #rkerusakan.'})
        set_fields('The Woman in Blue',opts={6:' #rkerusakan.'})
    if code=='gre':
        set_fields('Ghosts',opts={3:'[Αποδοχή] #gΠάρε #g3 Αιθέριους. #rΧάσε #r'})
        set_fields('Addict',texts={2:'Αρπάζεις το κειμήλιο. Ο άνδρας σε καταριέται καθώς απομακρύνεσαι.'},
                   opts={4:'[Λήστεψε] #gΠάρε #gένα #gΚειμήλιο. #rΚατάρα #r- #rΝτροπή.',5:'[Φύγε]'})
        set_fields('Drug Dealer',texts={2:'Σου κάνει δύο ενέσεις. Όταν συνέρχεσαι, ο άγνωστος έχει εξαφανιστεί.'},
                   opts='[Δοκίμασε] #gΠάρε #gΝ.Τ.Ο.Π.Α.|[Γίνε πειραματόζωο] #gΜεταμόρφωσε #g2 #gκάρτες.|[Πιες το μείγμα] #gΠάρε #gένα #gειδικό #gκειμήλιο.|[Φύγε]|[Κλειδωμένο] Χρειάζεσαι 2 κάρτες.|Διάλεξε δύο κάρτες.')
    if code!='nor':return data
    set_fields('Falling',texts={5:'Du faller i det uendelige. Idet du våkner, er du allerede på bakken.'},opts={8:'[Land]'})
    set_fields('Winding Halls',texts={4:'Du bruker en evighet på å finne veien tilbake. Utmattet kjenner du endelig igjen gangen foran deg.'},
               opts={6:'[Gå tilbake] #rMist #r',7:' #rmaks #rHP.'})
    set_fields('SecretPortal','Hemmelig portal',
               'Foran deg svever en portal. På den andre siden skimter du en mektig motstander.|Du hopper gjennom åpningen. På et øyeblikk er du ved slutten av etasjen.|Du velger å fortsette til fots. Hvem vet hvor portalen fører?',
               '[Gå gjennom] Dra direkte til sjefen.|[Dra]')
    set_fields('Golden Idol',opts={6:' #rmaks #rHP.'})
    set_fields('Nest','Redet',
               'En lang rekke kultister snor seg gjennom hallen. Alle venter på å få komme frem til alteret.|Du stiller deg i kø. På alteret ser du en dolk og en sekk med gull.|Du blir stående. Et dypt kutt i armen er prisen for den skarpe ritualdolken.|Du griper gullet og løper. De merker det ikke engang.',
               '[Bli i køen] #gFå #gritualdolken. #rMist #r| #rHP.|[Grip og løp] #gFå #g| #ggull.|[Dra]|[Fortsett]')
    set_fields('Addict',texts={2:'Du river relikvien til deg og løper. Mannen roper en forbannelse etter deg.'},
               opts={4:'[Ran] #gTa #grelikvien. #rFå #rforbannelsen #rSkam.',5:'[Dra]'})
    set_fields('SensoryStone','Sansesteinen',
               'Blant de underlige formene finner du en lysende stein. Du kjenner en trang til å berøre den.|En skarp smerte skyter gjennom deg idet du berører steinen. Et fremmed minne dukker opp ...|#rFRYKT. En demon ruver over deg. Du ba om styrke, og nå står du alene blant de falne.|#gTRIUMF. Restene av det store udyret ligger foran deg. Du løfter skallen og gjør deg klar til å vende hjem.|#bFORVIRRING. Et glimt av blått. Noe i deg våkner, og du ser de andre maskinene med nye øyne.|#pRO. To skapninger nærmer seg. Du trekker pusten og venter på det rette øyeblikket.',
               '[Husk] #gFå #g1 #gfargeløst #gkort.|[Husk] #gFå #g2 #gfargeløse #gkort. #rMist #r|[Husk] #gFå #g3 #gfargeløse #gkort. #rMist #r| #rHP.|[Dra]|[Berør]')
    set_fields('WeMeetAgain','Vi møtes igjen!',
               '«Vi møtes igjen!» En fremmed med en stor veske smiler bredt til deg. Han vil gjerne bytte.|«Utsøkt!» Han tømmer flasken i én slurk og raper fornøyd.|«Flott! Dette kommer godt med hvis jeg møter de maskerte bandittene igjen.»|«Utmerket! Dette skal jeg undersøke nærmere.»|«Au! Så slem du kan være!» Han løper sin vei.|Han roter i vesken. «Se hva jeg har til deg i dag! Ta den!»',
               '[Gi drikk] #rMist |[Låst] Du trenger en drikk.|[Gi gull] #rMist #r|[Låst] Du trenger 50 gull.|[Gi kort] #rMist |[Låst] Du trenger et kort.|. #gFå #gen #grelikvie.|[Angrip]|[Dra]| #rgull')
    set_fields('Designer','Spirets skredder',
               'Du får øye på en fargerik liten butikk. En skredder ser kritisk på klærne dine.|«Slik kan du ikke gå rundt. Hva skal jeg gjøre med dette?»|«Sånn! Ha det bra!»|Du slår ham så hardt at du skader hånden. Det føltes likevel godt.',
               '[Fortsett]|[Tilpasning] #rBetal #r|[Opprydding] #rBetal #r|[Full pakke] #rBetal #r|[Slå] #rMist #r| #rHP.| #rgull. |#gOppgrader #g| #gtilfeldige #gkort.|#gOppgrader #gett #gkort.|#gFjern #gett #gkort.|#gForvandle #g| #gkort.|#gFjern #gett #gkort og #goppgrader #gett #gtilfeldig #gkort.|[Dra]|Velg et kort å oppgradere.|Velg to kort å forvandle.|Velg et kort å fjerne.')
    set_fields('Colosseum','Arenaen',
               '@SMELL!@ Det blir svart ...|Du våkner med bankende hode på et stadion fullt av tilskuere. |En kjempe med gullkrone brøler fra tribunen. «Nå begynner kamp nummer |!» En port åpner seg på den andre siden.|«Bra gjort, svekling!» Gull og konfetti regner ned. «Nå begynner den virkelige kampen!» Du ser en åpning i muren. Vil du flykte mens alle ser en annen vei?',
               '[Fortsett]|[Kjemp]|[Feighet] Røm.|[Seier] En hard kamp med store belønninger.')
    set_fields('FaceTrader','Ansiktshandleren',
               'Du går forbi en statue med masker i hendene. Noen bak deg hvisker «Stopp».|Du snur deg brått. En skikkelse stirrer på deg. «Ansikt. Får jeg røre? Kanskje bytte?»|«Betaling? Betaling.» Du får en pose gull og skynder deg vekk. Han hadde ikke noe ansikt.|«Til meg? Å, ja!» Før du rekker å reagere har dere byttet ansikt.|«Stopp. Stopp. Stopp.» Det var nok best å gå.',
               '[Berør] #rMist #r| #ggull.|[Bytt] 50 % godt ansikt, 50 % dårlig ansikt.|[Dra]|[Fortsett]| #rHP, #gfå #g')
    set_fields('Ghosts','Spøkelsesrådet',
               'Bleke skikkelser samler seg rundt deg. En av dem flyter nærmere. «Vil du smake på kraften vår?»||«Utmerket!» Skikkelsene glir gjennom deg og forsvinner. Du føler deg merkelig hul.|«Så skuffende.» Bare den uhyggelige latteren blir igjen.',
               '[Godta] #gFå #g5 #ggjenferd. #rMist #r| #rmaks #rHP.|[Avslå]|[Godta] #gFå #g3 #ggjenferd. #rMist #r||[Dra]')
    set_fields('Vampires',texts={5:'I en mørk gate møter du bleke skikkelser. «Bli med oss, du ødelagte, og kjenn Spirets varme.»'},opts={1:' #rmaks #rHP.'})
    set_fields('Drug Dealer',texts={2:'Etter to sprøytestikk svartner det for deg. Da du våkner er mannen borte.',3:'Du drikker blandingen i én slurk. Musklene rykker til og fylles med ny kraft.'},
               opts='[Prøv J.A.X.] #gFå #gJ.A.X.|[Bli forsøksperson] #gForvandle #g2 #gkort.|[Drikk mutagenet] #gFå #gen #gspesiell #grelikvie.|[Dra]|[Låst] Du trenger to kort.|Velg kort.')
    set_fields('MindBloom','Sinnet blomstrer',
               'Mens du går gjennom kaoset, blir tankene dine plutselig virkelige. Følelsen er i ferd med å forsvinne. Hva gjør du?|Kan det virkelig være så lett?|Alt gir mening. Snart vil du glemme det igjen.',
               '[Jeg er krig] #rKjemp mot en sjef fra akt 1. #gFå #gen #gsjelden #grelikvie.|[Jeg er rik] #gFå #g999 #ggull og #r2 #rNormalitet.|[Jeg er frisk] #gFå #gfull #ghelse og #rTvil.|[Jeg er våken] #gOppgrader #galle #gkort. #rIngen #rmer #rhelbredelse.|[Dra]')
    set_fields('NoteForYourself','En lapp til deg selv',
               'Du legger merke til en løs stein i en søyle.|Bak steinen ligger en brettet lapp og et kort. Du kjenner igjen din egen håndskrift.|Velg et kort å legge igjen.|Hva er det som foregår?',
               '[Fortsett]|[Ta og gi] #gFå | og legg igjen et kort.|[Ignorer]|[Dra]')
    return data
