// SPDX-License-Identifier: GPL-3.0-or-later

#include "preference_codec.hpp"
#include "save_store.hpp"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QFile>
#include <QDir>
#include <QTemporaryDir>

#include <cstdlib>
#include <iostream>

using namespace sudoku8020;

namespace {

int passed = 0;
int failed = 0;

void check(bool condition, const char* label)
{
    if (condition) {
        ++passed;
        std::cout << "PASS: " << label << '\n';
    } else {
        ++failed;
        std::cout << "FAIL: " << label << '\n';
    }
}

} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);

    const QStringList backgrounds =
        QDir(":/backgrounds").entryList(QDir::Files);

    const QString mountains =
        QStringLiteral("mountains-01.jpg");

    const QString forest =
        QStringLiteral("new-forest-01.jpg");

    struct PhotoResource {
        const char* filename;
        const char* sha256;
    };

    const PhotoResource expected[] = {
        {"mountains-01.jpg",
         "2f7d6e9b1b271f287c0b3dd8644566ffcebfd8cd2be3adbe299d365fdaf064db"},
        {"new-forest-01.jpg",
         "5b6f4d012790dabf820d31e5cc846e90591565e360d7a10dcb7758f8e4fe4bd7"},
        {"personal-saguaro-hills.jpg",
         "ef66ee365ac97698c091f66e3ce424d0115bd5b91fb05ad856488315154ec4cf"},
        {"personal-prairie-fence.jpg",
         "dd6fc7541d3982b2a48deb16ec5218438d5a9274119b58f82752926b142a609c"},
        {"personal-snowy-forest.jpg",
         "d4562aca291b220fb17462683966a0b8c162e6793b68338644cb24a5d6852810"},
        {"personal-spring-blossoms.jpg",
         "39e3916dc5938820fd86312b894680a44062f8ed15bb28f29512892eb5d85970"},
        {"personal-rocky-coast.jpg",
         "e90225bcdd4f5471fef93a3399f5e8095f33f3241ab4537505cee236e2467f30"},
        {"personal-green-pasture.jpg",
         "c38d1caf787043e506e62d51b93266485857cc51246517a1024f833561194dfc"},
        {"personal-water-sunset.jpg",
         "8ee3ea33b4a7b08d3b88e60863fbb457daa1ecf0a079ef72f401edb884271f8e"},
        {"personal-red-blossoms.jpg",
         "b3c2c2ed54f7759d548d78942ca9caed96b8b28133edd1bd110930a03d1d36a4"},
        {"personal-green-headland.jpg",
         "5b08270e2e3e0d0bf9936c18601db64c1f04a78eab957228fd7853c977f6ce75"},
        {"personal-alpine-valley.jpg",
         "3a170af20a3a33b44ef272602cdfd962f502cefc3ea7d9dbcb8e3dadf7a4c6f1"},
        {"personal-hawaiian-beach.jpg",
         "5aaf9b6aa6aefaf5e246b6dcb4ce9afc33de861864983661ec0dc1f7080a14c4"},
        {"personal-joshua-trees.jpg",
         "b5fd3f1c4375b9509e3d5b96d60fad2019c9ce8795232899279a40bb7ab8af29"},
        {"personal-snowy-ridge.jpg",
         "5b9c572a9e23b13f2448e4cf8304851b58dd68c5af1df4ae09a7d7d3c0174a79"},
        {"personal-winter-river.jpg",
         "81570b7d0707ad22aeef0644df653ceea41f2d9251b15542cb71a3e74a2644c0"},
        {"personal-stormy-coast.jpg",
         "401566061d104f1ab663972b0e466e7d2b06cfc0c5b6a80eac4ab05b636302d7"},
        {"personal-snowcapped-peak.jpg",
         "cb3b38b2b4f9415ffaa4199e21f1c4e66491eff8c6aec131393a6db108006603"},
        {"personal-great-waterfall.jpg",
         "4ca1ff072d3cf194a5b0f6ac7f62dcafb743fbf0715b78cc4eaa0f3f7248c842"},
        {"personal-glacial-ice.jpg",
         "1f4fce53ffba7ae86465ad1a819af0474e9dcd86593b6a8d1a1453c7938f7c2e"},
        {"personal-clouded-glacier.jpg",
         "e0501ad2e5eb3d795fdcdefde125574aaef7ea5d332ad2264cacd4a009a1307f"},
        {"personal-iceberg-lagoon.jpg",
         "7c7ae399631fb7558aa3ba80548eb6df8b5288a060affb3aef7c9a6d3c78cd41"},
        {"personal-green-mountain-meadow.jpg",
         "824c422ef84307f0cc6b560271de38878b33b0250977ce3275e50800cd28f3aa"},
        {"personal-mountainside-farm.jpg",
         "7645c522867e405fd71f3c67674152a564726ce13f3aaa733bfeaf18ca1e7207"},
        {"personal-black-sand-coast.jpg",
         "e60a73b69a117b92425ac6950f583c7bbf08212c91d0f9ad5782a497876833ee"},
        {"personal-coastal-grassland.jpg",
         "095495795ea301eaa331f76ad8592f1ee19bd41785b805d7b2d130b1ba0e21d3"},
        {"personal-alpine-wildflowers.jpg",
         "7c63b93238edebfc66358c18de4d86273e78d6ae9ac3fcf536e476c76bbb21ff"},
        {"personal-forest-canopy.jpg",
         "752c94347ae25d46cd1079ce73ac7fa09400699381cb68ebec2879e4195bcb6c"},
        {"personal-rolling-hills.jpg",
         "1ced176c3aa1a9a07ea58b9ec3d613c29d9e0d33f4611681b0bc9fe1a83ff935"},
        {"personal-crimson-leaves.jpg",
         "fabffad00b0f95dc59684e49ca8a689a999950dafb13e79adea8d36023e2d21e"},
        {"personal-forest-sunbeams.jpg",
         "7e03f836216a604dee381b3c0389cd86db7e5e6174ddb7912431c67f94f875fe"},
        {"personal-pebbled-shore.jpg",
         "a65241c06832fa3700a9ad80686f64a9d526bdabf9d5f391756cd95074c4aafa"},
        {"personal-woodland-stream.jpg",
         "441163630da4637fc074030dd008a811abbc045180157f46a0cf28ea10d0bc44"},
        {"personal-forest-renewal.jpg",
         "30e3a1fa5d22f2ad6dda6d49e8507e4c670c0c085c256aa4834dd62540d6cd4d"},
        {"personal-blue-lake.jpg",
         "df4427692abeacb293ff87643dce6f8e09473fa1e5315bc6d613a915b202936e"},
        {"personal-pink-flowers.jpg",
         "60b1dfefca7a43cd8e6b99ee96b8be509c284ac7582ffbea989f74c149c8a695"},
        {"personal-ocean-surf.jpg",
         "2fbe9537b7040478442861b40f5cca2c6355bc78a0705c828f2bc839c3c43689"},
        {"personal-tropical-boardwalk.jpg",
         "c133e55698ac5ded2a11a5b4ff199f108fc0a7ad8efbfbf07e41afcc7f46d052"},
        {"personal-turquoise-lagoon.jpg",
         "769e09d187b11622d243abb849b41d006786772fc81ca573f542125dd0b3fb40"},
        {"personal-irish-pasture.jpg",
         "34200041f6e40dd479889da9bdbf4f9539db7f7571da3b79116a0b1cdf9555a4"},
        {"personal-lone-coastal-tree.jpg",
         "d05ba79c5e4a425df6463592333d6c89e11b2b84193cb884c2388f9b0915508e"},
    };

    QStringList expectedNames;
    bool allHashesMatch = true;

    for (const auto& entry : expected) {
        const QString filename = QString::fromLatin1(entry.filename);
        expectedNames << filename;

        QFile resource(QStringLiteral(":/backgrounds/") + filename);

        if (!resource.open(QIODevice::ReadOnly) ||
            QCryptographicHash::hash(
                resource.readAll(),
                QCryptographicHash::Sha256
            ).toHex() != QByteArray(entry.sha256)) {
            allHashesMatch = false;
            std::cout << "Resource mismatch: " << entry.filename << '\n';
        }
    }

    expectedNames.sort();
    QStringList discoveredNames = backgrounds;
    discoveredNames.sort();

    check(
        backgrounds.size() == 41 &&
        discoveredNames == expectedNames,
        "Discover exactly all 41 embedded photographic resources"
    );

    check(
        allHashesMatch,
        "All 41 embedded photographs match accepted SHA256 checksums"
    );

    bool allManual = true;
    bool allRandom = true;

    for (const auto& filename : expectedNames) {
        PreferenceSnapshot candidate;
        candidate.backgroundFile = filename;
        candidate.backgroundChoice = filename;

        const auto manualJson = PreferenceCodec::encode(candidate);
        const auto manual = PreferenceCodec::decode(manualJson, backgrounds);

        if (!manual || PreferenceCodec::encode(*manual) != manualJson)
            allManual = false;

        candidate.backgroundChoice = QStringLiteral("random");

        const auto randomJson = PreferenceCodec::encode(candidate);
        const auto random = PreferenceCodec::decode(randomJson, backgrounds);

        if (!random || PreferenceCodec::encode(*random) != randomJson)
            allRandom = false;
    }

    check(allManual, "Round trip manual selection for every photograph");
    check(allRandom, "Round trip random retained photograph for every photograph");

    PreferenceSnapshot defaults;

    defaults.backgroundFile = mountains;

    const QJsonObject defaultJson =
        PreferenceCodec::encode(defaults);

    const auto decodedDefaults =
        PreferenceCodec::decode(
            defaultJson,
            backgrounds
        );

    check(
        decodedDefaults.has_value(),
        "Decode default appearance preferences"
    );

    check(
        decodedDefaults &&
        decodedDefaults->opacityPercent == 55,
        "Preserve default 55-percent opacity"
    );

    check(
        decodedDefaults &&
        decodedDefaults->backgroundChoice ==
            QStringLiteral("random"),
        "Preserve random photograph mode"
    );

    PreferenceSnapshot customized;

    customized.opacityPercent = 40;
    customized.photographicBackground = false;

    customized.backgroundChoice = forest;
    customized.backgroundFile = forest;

    customized.highlightConflicts = false;
    customized.highlightRelated = false;
    customized.allowHints = false;

    const QJsonObject state =
        PreferenceCodec::encode(customized);

    const auto decoded =
        PreferenceCodec::decode(state, backgrounds);

    check(
        decoded &&
        PreferenceCodec::encode(*decoded) == state,
        "Exact custom preference round trip"
    );

    check(
        decoded &&
        !decoded->photographicBackground,
        "Preserve disabled photograph display"
    );

    check(
        decoded &&
        decoded->backgroundChoice == forest &&
        decoded->backgroundFile == forest,
        "Preserve manually selected photograph"
    );

    check(
        decoded &&
        !decoded->highlightConflicts &&
        !decoded->highlightRelated &&
        !decoded->allowHints,
        "Preserve disabled gameplay assistance"
    );

    QStringList reversed;
    reversed << forest << mountains;

    check(
        PreferenceCodec::decode(
            state,
            reversed
        ).has_value(),
        "Restore photograph by filename instead of index"
    );

    QJsonObject random = state;

    random.insert(
        "backgroundChoice",
        QStringLiteral("random")
    );

    check(
        PreferenceCodec::decode(random, backgrounds)
            .has_value(),
        "Accept random mode with retained photograph"
    );

    bool validOpacity = true;

    for (int opacity = 30; opacity <= 100; opacity += 5) {
        QJsonObject candidate = state;

        candidate.insert("opacityPercent", opacity);

        if (!PreferenceCodec::decode(
                candidate,
                backgrounds))
            validOpacity = false;
    }

    check(
        validOpacity,
        "Accept all 15 supported opacity levels"
    );

    QTemporaryDir temporary;

    if (!temporary.isValid())
        return EXIT_FAILURE;

    const QString path =
        temporary.path() + "/preferences.json";

    check(
        SaveStore::write(path, state),
        "Write preferences using atomic storage"
    );

    const auto loaded = SaveStore::read(path);

    check(
        loaded.loaded() &&
        loaded.payload == state &&
        PreferenceCodec::decode(
            loaded.payload,
            backgrounds
        ).has_value(),
        "Restore exact saved preferences"
    );

    check(
        !PreferenceCodec::decode(
            state,
            QStringList()
        ),
        "Reject unavailable photograph inventory"
    );

    QJsonObject invalid = state;

    invalid.insert("schema", 2);

    check(
        !PreferenceCodec::decode(invalid, backgrounds),
        "Reject unsupported preference schema"
    );

    invalid = state;
    invalid.insert("opacityPercent", 25);

    check(
        !PreferenceCodec::decode(invalid, backgrounds),
        "Reject opacity below minimum"
    );

    invalid = state;
    invalid.insert("opacityPercent", 105);

    check(
        !PreferenceCodec::decode(invalid, backgrounds),
        "Reject opacity above maximum"
    );

    invalid = state;
    invalid.insert("opacityPercent", 42);

    check(
        !PreferenceCodec::decode(invalid, backgrounds),
        "Reject unsupported opacity increment"
    );

    invalid = state;
    invalid.insert("opacityPercent", 55.5);

    check(
        !PreferenceCodec::decode(invalid, backgrounds),
        "Reject fractional opacity"
    );

    invalid = state;
    invalid.insert(
        "opacityPercent",
        QStringLiteral("55")
    );

    check(
        !PreferenceCodec::decode(invalid, backgrounds),
        "Reject string opacity"
    );

    const QStringList booleanFields = {
        QStringLiteral("photographicBackground"),
        QStringLiteral("highlightConflicts"),
        QStringLiteral("highlightRelated"),
        QStringLiteral("allowHints")
    };

    bool strictBooleans = true;

    for (const auto& name : booleanFields) {
        invalid = state;
        invalid.insert(name, 1);

        if (PreferenceCodec::decode(
                invalid,
                backgrounds))
            strictBooleans = false;
    }

    check(
        strictBooleans,
        "Reject nonboolean preference values"
    );

    invalid = state;
    invalid.remove("allowHints");

    check(
        !PreferenceCodec::decode(invalid, backgrounds),
        "Reject missing preference"
    );

    invalid = state;

    invalid.insert(
        "backgroundFile",
        QStringLiteral("unknown.jpg")
    );

    check(
        !PreferenceCodec::decode(invalid, backgrounds),
        "Reject unknown photograph"
    );

    invalid = state;
    invalid.insert("backgroundFile", mountains);

    check(
        !PreferenceCodec::decode(invalid, backgrounds),
        "Reject inconsistent manual photograph selection"
    );

    invalid = state;

    invalid.insert(
        "backgroundChoice",
        QStringLiteral("unknown.jpg")
    );

    check(
        !PreferenceCodec::decode(invalid, backgrounds),
        "Reject unknown manual selection"
    );

    invalid = state;
    invalid.remove("backgroundFile");

    check(
        !PreferenceCodec::decode(invalid, backgrounds),
        "Reject missing photograph identity"
    );

    std::cout
        << "\n=== PREFERENCE CODEC TEST SUMMARY ===\n"
        << "Passed: " << passed << '\n'
        << "Failed: " << failed << '\n';

    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
