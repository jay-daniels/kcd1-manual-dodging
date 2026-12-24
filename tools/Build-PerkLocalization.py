"""Build the single-row Dodger perk description patch for all supported KCD1 languages.

The original description is read at build time from each installed stock language
archive. The original XML tables and other keys are never copied to the output.
"""
from __future__ import annotations

import argparse
import pathlib
import re
import xml.etree.ElementTree as ET
import zipfile

KEY = "perk_dodger_desc"
ORIGINAL_XML = "text_ui_soul.xml"
PARAGRAPH_BREAK = "<br/>&nbsp;<br/>"
TRANSLATIONS = {
    "English": "Hold a direction and press Jump to dodge. Back + Jump also allows a backstep outside the dodge window. With a one-handed weapon and the other hand free, dodges have the widest timing window and backsteps cover the most ground. A longsword is in between; shields and polearms give the tightest timing and shortest backsteps.",
    "German": "Halte eine Bewegungsrichtung gedrückt und drücke die Sprungtaste, um auszuweichen. Rückwärts + Springen ermöglicht auch außerhalb des Ausweichfensters einen Rückwärtsschritt. Mit einer Einhandwaffe und freier Nebenhand ist das Ausweichfenster am größten und der Rückwärtsschritt am weitesten. Das Langschwert liegt dazwischen; mit Schild oder Stangenwaffe sind Ausweichfenster und Rückwärtsschritt am kürzesten.",
    "Czech": "Při úskoku drž směr pohybu a stiskni tlačítko skoku. Pohyb vzad a skok umožní odskočit dozadu i mimo časové okno pro úskok. S jednoruční zbraní a volnou druhou rukou máš na úskok nejvíce času a odskočíš nejdál. Dlouhý meč je střední cesta; se štítem či tyčovou zbraní je časové okno nejužší a úskok vzad nejkratší.",
    "Chineses": "按住移动方向键并按下跳跃键即可闪避。按住后退键并按下跳跃键，即使不在闪避时机内也能向后撤步。单手持械且另一只手空闲时，闪避时机最宽松，后撤距离最远。长剑居中；持盾或使用长杆武器时，闪避时机最严格，后撤距离最短。",
    "French": "Maintenez une direction et appuyez sur la touche de saut pour esquiver. Reculer et sauter permet aussi de bondir en arrière hors de la fenêtre d’esquive. Une arme à une main, l’autre main libre, offre la fenêtre d’esquive la plus large et le recul le plus important. L’épée longue est intermédiaire ; avec un bouclier ou une arme d’hast, la fenêtre et le recul sont les plus courts.",
    "Italian": "Tieni premuta una direzione e premi il tasto di salto per schivare. Indietro + salto permette di arretrare anche fuori dalla finestra di schivata. Con un’arma a una mano e l’altra libera, la finestra di schivata è più ampia e il passo all’indietro più lungo. Le spade lunghe sono una via di mezzo; con uno scudo o un’arma inastata la finestra è più stretta e il passo più corto.",
    "Japanese": "移動方向を入力したままジャンプすると回避できる。後退しながらジャンプすれば、回避のタイミングを外しても後方へステップできる。片手武器で反対の手が空いていると回避の受付時間が最も長く、後退距離も最も大きい。長剣はその中間で、盾や長柄武器を使う場合は受付時間も後退距離も最も短い。",
    "Korean": "이동 방향을 누른 채 점프하면 회피할 수 있습니다. 뒤로 이동하면서 점프하면 회피 타이밍을 놓쳐도 뒤로 물러설 수 있습니다. 한손 무기를 들고 다른 손을 비워 두면 회피 가능 시간이 가장 길고 후퇴 거리도 가장 깁니다. 장검은 그 중간이며, 방패나 장병기를 사용하면 회피 가능 시간과 후퇴 거리가 가장 짧습니다.",
    "Polish": "Przytrzymaj kierunek ruchu i naciśnij przycisk skoku, by wykonać unik. Cofanie się ze skokiem pozwala odskoczyć do tyłu także poza oknem czasowym uniku. Broń jednoręczna z wolną drugą ręką daje najszersze okno uniku i najdłuższy odskok w tył. Miecz długi jest rozwiązaniem pośrednim; z tarczą lub bronią drzewcową okno jest najwęższe, a odskok najkrótszy.",
    "Portuguese": "Mantenha uma direção pressionada e aperte o botão de pulo para esquivar. Recuar e pular também permite dar um passo para trás fora da janela de esquiva. Com uma arma de uma mão e a outra mão livre, a janela é mais ampla e o recuo, mais longo. A espada longa fica no meio-termo; com escudo ou arma de haste, a janela é mais estreita e o recuo, mais curto.",
    "Russian": "Удерживайте направление движения и нажимайте кнопку прыжка, чтобы уклониться. При движении назад нажатие прыжка позволяет отскочить назад даже вне окна уклонения. С одноручным оружием и свободной второй рукой окно уклонения самое широкое, а отскок назад самый дальний. Длинный меч занимает промежуточное положение; со щитом или древковым оружием окно самое узкое, а отскок самый короткий.",
    "Spanish": "Mantén pulsada una dirección y pulsa el botón de salto para esquivar. Retroceder y saltar también permite dar un paso atrás fuera de la ventana de esquiva. Con un arma de una mano y la otra libre, la ventana es más amplia y el paso atrás más largo. La espada larga queda en un punto intermedio; con un escudo o un arma de asta, la ventana es más estrecha y el paso más corto.",
    "Turkish": "Kaçınmak için bir hareket yönünü basılı tutup zıplama tuşuna bas. Geri hareket ederken zıplamak, kaçınma zamanlamasının dışında da geriye sıçramanı sağlar. Tek elli bir silah kullanıp diğer elini boş bıraktığında kaçınma için tanınan süre en uzun, geri sıçrama mesafesi en fazladır. Uzun kılıç bu ikisinin ortasındadır; kalkan veya sırıklı silah kullanırken hem süre hem mesafe en kısadır.",
    "Ukrainian": "Щоб ухилитися, утримуйте напрямок руху й натисніть кнопку стрибка. Рух назад і стрибок дають змогу відскочити навіть поза часовим вікном ухилення. З одноручною зброєю та вільною другою рукою вікно ухилення найширше, а відскок назад найдальший. Довгий меч є проміжним варіантом; зі щитом або древковою зброєю вікно найвужче, а відскок найкоротший."
}


def read_original(pak_path: pathlib.Path) -> tuple[str, str, str]:
    with zipfile.ZipFile(pak_path) as pak:
        root = ET.fromstring(pak.read(ORIGINAL_XML))
    if root.tag != "Table":
        raise ValueError(f"{pak_path.name}: unexpected localization table format")
    matching = [
        tuple(cell.text or "" for cell in row)
        for row in root
        if row.tag == "Row" and len(row) and row[0].text == KEY
    ]
    if len(matching) != 1 or len(matching[0]) != 3 or not all(matching[0]):
        raise ValueError(f"{pak_path.name}: expected a single complete three-cell Dodger description")
    return matching[0]


def patch_filename() -> str:
    manifest_path = pathlib.Path(__file__).resolve().parents[1] / "source" / "tuning" / "mod.manifest"
    name = ET.parse(manifest_path).findtext("info/name")
    if not name or not re.fullmatch(r"[A-Za-z0-9_]+", name):
        raise ValueError(f"{manifest_path}: invalid mod name")
    return f"text__{name.lower()}.xml"


def make_patch(original: tuple[str, str, str], language: str) -> bytes:
    key, source, localized = original
    # In the stock Czech PAK the middle cell is Czech, not English.
    source_language = "Czech" if language == "Czech" else "English"
    row = ET.Element("Row")
    for value in (
        key,
        source + PARAGRAPH_BREAK + TRANSLATIONS[source_language],
        localized + PARAGRAPH_BREAK + TRANSLATIONS[language],
    ):
        ET.SubElement(row, "Cell").text = value
    return b"<Table>\r\n" + ET.tostring(row, encoding="utf-8") + b"\r\n</Table>\r\n"


def verify_patch(pak_path: pathlib.Path, entry_name: str, original: tuple[str, str, str], language: str) -> None:
    with zipfile.ZipFile(pak_path) as archive:
        if archive.testzip() is not None or archive.namelist() != [entry_name]:
            raise ValueError(f"{pak_path.name}: invalid or unexpected PAK contents")
        root = ET.fromstring(archive.read(entry_name))
    if root.tag != "Table" or len(root) != 1 or root[0].tag != "Row":
        raise ValueError(f"{pak_path.name}: patch must contain only one row")
    cells = tuple(cell.text or "" for cell in root[0])
    original_key, source, localized = original
    expected = (
        original_key,
        source + PARAGRAPH_BREAK + TRANSLATIONS["Czech" if language == "Czech" else "English"],
        localized + PARAGRAPH_BREAK + TRANSLATIONS[language],
    )
    if len(cells) != 3 or cells != expected:
        raise ValueError(f"{pak_path.name}: translation verification failed")


def generate(game: pathlib.Path, output: pathlib.Path) -> None:
    stock = game / "Localization"
    available = {path.name for path in stock.glob("*_xml.pak")}
    expected = {f"{language}_xml.pak" for language in TRANSLATIONS}
    if not expected <= available:
        raise ValueError(f"Missing stock language archives: {sorted(expected - available)}")
    if available - expected:
        raise ValueError(f"Untranslated stock language archives: {sorted(available - expected)}")

    originals = {
        language: read_original(stock / f"{language}_xml.pak")
        for language in sorted(TRANSLATIONS)
    }
    entry_name = patch_filename()
    output.mkdir(parents=True, exist_ok=True)
    for language, original in originals.items():
        pak_path = output / f"{language}_xml.pak"
        # Fixed timestamp and ZIP metadata make the archives reproducible.
        info = zipfile.ZipInfo(entry_name, date_time=(1980, 1, 1, 0, 0, 0))
        info.compress_type = zipfile.ZIP_DEFLATED
        info.create_system = 0
        with zipfile.ZipFile(pak_path, "w") as archive:
            archive.writestr(info, make_patch(original, language), compresslevel=9)
        verify_patch(pak_path, entry_name, original, language)
    print(f"Dodger localization PTF: {len(originals)} languages, one key per PAK ({entry_name})")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=pathlib.Path)
    parser.add_argument("output", type=pathlib.Path)
    args = parser.parse_args()
    generate(args.game, args.output)
