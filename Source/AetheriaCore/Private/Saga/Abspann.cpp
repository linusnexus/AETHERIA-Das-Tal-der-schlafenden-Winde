// Nach dem letzten Stich: was aus den eigenen Antworten wurde, der Abspann und das, was danach offen bleibt.
#include "Daten.h"
#include "Aether/Errand.h"
#include "Aether/Folk.h"
#include "Aether/Game.h"

namespace aether {
struct Later { const char* ask; const char* t[3]; };
static const Later kLater[] = {
	{"wal", {"Isgard zählt nicht mehr. Manchmal bewegt sie noch die Lippen. Zu zweit fällt es nicht auf.", "«An den Grossen» stand auf dem Umschlag. Er liegt noch unter dem Kinn, und niemand hat ihn zurückgeschickt.", "Du hast es laut gesagt: Er darf aufhören. Er hat es gehört, und noch ein paar andere auch."}},
	{"tor", {"Das Tor von Hallgrund steht nachts offen. Grumbert sitzt daneben, damit es nicht allein ist.", "Jeden Abend klopft es im Berg. Dreimal. Ganz Winterruh klopft zurück.", "Die Suppenschüssel ist wieder in Hallgrund. Sie hat jetzt eine Delle mehr, und Tilla isst daraus."}},
	{"glut", {"In Glutzahn tragen sie das Holz jetzt manchmal falsch herum. Es heisst: wie der Lange.", "Skarri trommelt lauter. Aus Aschbrunn kommt jede Nacht eine Antwort, Hammer auf Amboss.", "Vor dem Maul der Drachin stehen zwei junge Birnbäume. Niemand hat zugegeben, dass er sie gepflanzt hat."}},
	{"schnitt", {"Der Zensor streicht nicht mehr. Er schreibt jetzt an den Rand: «hier vorsichtig».", "In der Mitte des Musters stand wirklich eine Entschuldigung. Orsina hat trotzdem die Breite nachgemessen.", "Orsina hat die Mitte nicht geschätzt. Sie hat sie nachgerechnet, dreimal, und dann genickt."}},
	{"mond", {"Mena zeigt die Linie jedem, der sich auf die Bank setzt. Langsam, mit dem Finger.", "Die Bank auf dem Mond hat neunzig Jahre gewartet. Jetzt sitzt fast immer jemand darauf.", "In vierzig Jahren blühen die Lilien. Bei Lerua steht der Teller schon bereit."}},
	{"boden", {"Pelis hat Schuhe geschenkt bekommen. Sie hängen in Hochlaub an einem Ast, weit oben.", "Die Laterne, die gewartet hat, hat einen Namen. Olmar sagt ihn jeden Abend als letzten.", "Vierzig Paar Schuhe stehen noch auf der untersten Stufe. In einem brütet ein Zaunkönig."}},
	{"loch", {"Das alte Leinen steht noch im Rahmen. Man sieht mehr Flicken als Tuch.", "Das alte Leinen hing die ganze Zeit im Licht. Fenja hat ihm jeden Abend gute Nacht gesagt.", "Jeden Abend lag ein Stein auf dem Kirschentuch, jeden Morgen war er weg. Nilo hat sie gefunden. Sie liegen auf dem Dach."}},
	{"kurbel", {"In Siebenwimpel dreht man noch immer drei Mal. Man schaut dabei jetzt nach oben.", "Der Drache Sturm ruckt jeden Morgen viermal. Die vierte ist also doch nicht mehr privat.", "Balz hält seine Drachen manchmal nur, ohne zu drehen. Sie machen es genauso."}},
	{"baum", {"«Wir sind noch da», sagt der Baum in Winterruh, wenn es taut. Es stimmt jedes Mal.", "Platz zehn in Winterruh ist besetzt. Dort sitzt Oda und erzählt.", "Am Baum in Winterruh hängt ein Atemzug. Kinder halten das Ohr daran, wenn sie nicht schlafen können."}},
	{"sagen", {"Alle haben es am selben Tag erfahren. Am nächsten kam jeder mit einer Nadel.", "Ihr habt es für euch behalten, bis ihr mehr wusstet. Gemerkt haben es trotzdem alle.", "Oda wusste es natürlich. Sie hat nur gewartet, bis jemand fragt."}},
	{"braut", {"Sie weiss jetzt, wie es war. Die Kerzen sind aus, und in Aschbrunn hat man jemanden lachen hören.", "Er hat sie die ganze Zeit geliebt. In Aschbrunn sagt man so etwas jetzt früher.", "Die Gäste sind heimgegangen. Ihre Stühle haben sie an den Tisch gerückt, alle hundert."}},
	{"ring", {"Der erste Ring liegt auf ihrem Teller in der Kapelle. Imke staubt ihn ab, jeden Sonntag.", "Der erste Ring ist ein Griff am Brunnen. Wer Wasser holt, gibt ihm kurz die Hand.", "Aus dem ersten Ring wurde ein Nagel. Er hält irgendwo in Aschbrunn etwas zusammen. Brenna sagt nicht, was."}},
	{"wache", {"Kasim hat sich hingesetzt. Er weiss jetzt, welches Bein zuerst kommt: beide.", "Kasim zählt nicht mehr bis zwölf. Er sagt elf Namen, und elf Leute sagen: Ja?", "Kasim hat fertig gezählt. Alle zwölf sitzen beim Frühstück und streiten, wer heute Wache hat."}},
	{"nacht", {"Die Nacht lag bei Yuna in der Truhe. Die Winterdecken schlafen seither durch.", "«Bitte nicht wenden» stand am Glas. Alle kamen, um es zu lesen, und niemand hat es gewendet.", "Nilo hat noch ein Korn Nacht. Er streut es sich auf die Augen, wenn er etwas nicht sehen will. Meistens Rüben."}},
	{"augen", {"Fenja hat den Himmel gewebt. Der Topflappen hängt daneben, auf ihren Wunsch.", "Yuna hat den Himmel gewebt, mit geschlossenen Augen. Er ist gerader als alles davor.", "Den Himmel haben vier Hände gewebt. In der Mitte ist ein Streifen, der niemandem gehört."}},
	{"post", {"Mira trägt Wollsocken. Auch im Sommer.", "Zwei Botinnen haben am selben Abend zwei Briefe geöffnet und einander vorgelesen.", "Miras Brief ist noch zu. Er wiegt fast nichts, und sie trägt ihn überallhin."}},
	{"chronik", {"In Kasimirs Chronik gibt es einen Strich, mit Lineal gezogen. Es ist der schönste Strich im ganzen Buch.", "Am Rand der Chronik steht: «Wir haben uns geirrt, und zwar mit Absicht.» Darunter ist noch Platz.", "Kasimir liest jeden siebten Tag vor. Rurik bringt Suppe. Man muss inzwischen früh kommen."}},
	{"brief", {"Sunnas Brief liegt oben bei den Glocken. Der Wind liest ihn zuerst.", "Sunnas Brief steckt im Tuch, und das Tuch steckt im Himmel. Das gilt als zugestellt.", "Yuna hat Sunna geantwortet. Der Umschlag war dünn. Die Antwort kam trotzdem an."}},
	{"gast", {"Olin hat fertig gegessen. Es dauerte bis zum Abend, und niemand hat gedrängt.", "Olin kleckert jetzt regelmässig. Er wird besser.", "Olin putzt noch immer die Schuhe ab, auch wenn niemand mehr darum bittet."}},
	{"fallen", {"Drüben ist eine Tasse zersprungen. Seither gibt es dort Scherben, Feste und einen Besen.", "Ajnef hat selbst losgelassen. Sie erzählt es jedem, der kommt, und es kommen jetzt viele.", "Deine Münze liegt drüben auf dem Platz, schief. Man geht sonntags hin und schaut."}},
	{"olin", {"Nilo und Olin teilen sich ein Zimmer. Am Abend sieht es darin aus wie am Morgen.", "Drüben steht ein Apfelbaum. Er ist schief gewachsen, und seine Äpfel hören auf.", "Olin wohnt auf der Schwelle. Morgens hier, abends dort, und dazwischen macht er alle Türen auf."}},
	{"knopf", {"Aurels Knopf hat eine Macke auf der Rückseite. Du hast gesagt, er sei wunderschön. Beides stimmt.", "Du hast gefragt, wer den Knopf hält. Aurel hat dich dabei angesehen.", "Ob man einen Knopf braucht, hat sich am Schluss gezeigt. Aurel hat nichts gesagt. Man hat es gehört."}},
	{"dunkel", {"Vierzehn Teller im Dunkeln. Es war das beste Essen, von dem niemand weiss, wie es aussah.", "Als es dunkel wurde, habt ihr die Laternen geholt. Nilo hat allen heimgeleuchtet, auch denen, die schon daheim waren.", "Die Nadel kam von selbst aus dem Balken. Das Loch darin lässt Aurel, wie es ist."}},
	{"halt", {"Du hast gesagt, du seist gleich zurück. Du warst es.", "Du hast gesagt, dass du Angst hast. Siebzig Leute hatten sie auch und haben trotzdem festgehalten.", "Das Lied über die Suppe hat neunundzwanzig Strophen. In der letzten bist du die Petersilie."}},
	{"rand", {"Fünf Umschläge, fünfmal derselbe Satz: «Danke. Ihr könnt loslassen.» Sie haben es getan.", "Vier kamen zur Suppe. Dem fünften, dem Haus, habt ihr einen Teller vor die Tür gestellt.", "Du hast es allen fünfen selbst gesagt. Es hat länger gedauert. Es kam auch weiter."}},
	{"naht", {"Am Himmel steht eine feine rote Naht. Sunna und Toras ruhen. Das Geschirr ist gemacht.", "Am Himmel sitzt ein Knopf. Einmal am Tag geht er auf, und du weisst, warum.", ""}}};
const char* sagaLater(const std::string& ask, int answer) { for (const Later& l : kLater) if (ask == l.ask && answer >= 1 && answer <= 3) return l.t[answer - 1]; return ""; }

std::vector<SagaCredit> sagaCredits(const Facts& f) {
	std::vector<SagaCredit> v; auto put = [&](const char* art, std::string t) { v.push_back({art, std::move(t)}); }; if (!f.has("szene.5.naht")) return v; static const char* const num[] = {"", "I", "II", "III", "IV", "V"};
	put("gross", "Es hält."); put("", "Das Tal liegt dazwischen. Oben ist Licht, unten ist Dunkel, und um sechs gibt es Suppe."); put("luecke", "");
	int akt = 0; for (const SagaStep& s : sagaSteps()) { if (std::string(s.done).rfind("szene.", 0) != 0) continue; const SagaScene* c = sagaScene(s.done + 6); if (!c || !*c->ask) continue; const char* t = sagaLater(c->ask, int(f.get(std::string("wahl.") + c->ask))); if (!*t) continue; if (s.akt != akt) { akt = s.akt; put("titel", std::string("Akt ") + num[akt] + ": " + sagaActName(akt)); } put("", t); }
	put("luecke", ""); put("titel", "Es ruhen"); std::string zeile; int n = 0; const std::vector<BookPage> B = wardenBook(f); for (const BookPage& p : B) if (p.known == 3) { zeile += (zeile.empty() ? "" : " · ") + p.name; if (++n % 5 == 0) { put("namen", zeile); zeile.clear(); } } if (!zeile.empty()) put("namen", zeile);
	if (n == int(B.size())) put("", int(f.get("wahl.naht")) == 2 ? "Dreiundvierzig. Der vierundvierzigste darf abends heim." : "Dreiundvierzig, und keiner fehlt."); put("luecke", "");
	put("titel", "Es hielten das Tuch"); put("namen", "Yuna · Fenja · Mira · Aurel · Nilo · Ilda"); put("namen", "Olin · Arim · Anuy · Lerua · Ajnef"); for (const VillageDef& d : villages()) { std::string l; for (const FolkDef& q : folkDefs()) if (q.village >= 0 && &villages()[size_t(q.village)] == &d) l += (l.empty() ? "" : " · ") + std::string(q.name); if (!l.empty()) put("namen", std::string(d.name) + ": " + l); }
	put("luecke", ""); put("titel", "Und du"); put("", "Du hast nicht losgelassen."); put("luecke", ""); return v;
}
std::vector<SagaCredit> sagaRest(const Facts& f) { // was danach noch zu tun ist: art ist der Titel, text der Stand
	std::vector<SagaCredit> v; if (!f.has("szene.5.naht")) return v; auto put = [&](const char* a, std::string t) { v.push_back({a, std::move(t)}); };
	put(int(f.get("wahl.naht")) == 2 ? "Der Knopf" : "Die Naht", int(f.get("wahl.naht")) == 2 ? "Einmal am Tag am Rahmen auf dem Dorfplatz öffnen. Sunna und Toras kommen gern." : "Gegen Abend sieht man sie vom Rahmen auf dem Dorfplatz am besten.");
	const int da = errandsDone(f, -1), all = int(errands().size()); if (da < all) put("Bitten", std::to_string(all - da) + " Leute im Tal hätten noch etwas."); else put("Bitten", "Alle erledigt. Man grüsst dich in jedem Dorf mit Namen.");
	put("Hüter", "Sie ruhen und üben gern. Wer an ihren Platz zurückkehrt, bekommt einen Kampf unter Freunden."); put("Besuch von drüben", "Arim, Anuy, Lerua und Ajnef haben jetzt Ausgang. Jede Woche, jeder an seinem Tag."); put("Das Tal", "Gondeln, Segel, Glocken, Brot. Es wird nie fertig. Das ist Absicht."); return v;
}

// ------------------------------------------------------------------ Danach: einmal am Tag den Knopf oeffnen, oder am Abend nach der Naht schauen
bool sagaAfter(const Facts& f, float day, float hour, const char** label) {
	if (!f.has("szene.5.naht") || int(f.get("danach.tag")) == int(day) + 1) return false; const bool knopf = int(f.get("wahl.naht")) == 2; if (knopf ? hour < 6 || hour > 20 : hour < 16.5f || hour > 22) return false; if (label) *label = knopf ? "Den Knopf öffnen" : "Nach der Naht schauen"; return true;
}
std::vector<SagaLine> sagaAfterLines(int wahl, int mal) {
	static const std::vector<std::vector<SagaLine>> knopf = {
		{{"", "Der Knopf knarrt. Von oben fällt Licht, von unten steigt Dunkel, und am Brunnen stehen zwei."}, {"Sunna", "Du hast den Topf wieder nicht eingeweicht."}, {"Toras", "Ich habe auf dich gewartet. Das ist auch eine Art von Einweichen."}},
		{{"Toras", "Es ist warm bei euch. Ich hatte vergessen, wie sich das am Rücken anfühlt."}, {"Sunna", "Dreh dich um. Vorn ist es auch warm."}},
		{{"Sunna", "Ich habe heute einen neuen Vogel gemacht. Er ist missglückt. Er singt nachts."}, {"Toras", "Gib ihn mir."}},
		{{"Toras", "Wer war der Kleine, der mir einen Apfel hingelegt hat?"}, {"Sunna", "Das waren zwei. Der eine hat ihn hingelegt, und der andere hat abgebissen."}},
		{{"Sunna", "Ylva hätte das gefallen."}, {"Toras", "Ylva hätte gesagt, es ziehe."}, {"Sunna", "Ja. Und dann hätte sie Tee gemacht."}},
		{{"Toras", "Erzähl mir vom Morgen."}, {"Sunna", "Er war rosa. Erzähl mir vom Abend."}, {"Toras", "Er war lang."}},
		{{"Sunna", "Hältst du ihn gern, den Knopf?"}, {"", "Du überlegst. Die beiden warten. Sie haben gelernt zu warten."}, {"Toras", "Das ist ein Ja. Ich kenne das. Man merkt es daran, dass man morgens wiederkommt."}}};
	static const std::vector<std::vector<SagaLine>> naht = {
		{{"", "Die Sonne steht tief. Quer darüber läuft die Naht, rot und ein wenig krumm. Fenja würde nichts daran ändern."}},
		{{"", "Eine Wolke bleibt an der Naht hängen, überlegt es sich und zieht weiter."}},
		{{"", "Wenn man lange hinschaut, hört man es klappern. Teller vielleicht. Sehr weit weg und sehr zufrieden."}},
		{{"", "Heute ist sie rosa, mit einem Zipfel. Yuna steht neben dir und fragt nach der Farbe. Du sagst es ihr."}},
		{{"", "Der achte Stich von links ist deiner. Du erkennst ihn sofort. Er ist der einzige, der gerade ist. Fast."}}};
	const auto& v = wahl == 2 ? knopf : naht; return v[size_t(mal) % v.size()];
}
} // namespace aether
