#include "TrafficSystem.h"
#include "GeometryUtils.h"
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

void TrafficSystem::addTri(Verts& v, V3 a, V3 b, V3 c, V3 col) {
    GeometryUtils::addTri(v, a, b, c, col);
}

void TrafficSystem::addQuad(Verts& v, V3 a, V3 b, V3 c, V3 d, V3 col) {
    GeometryUtils::addQuad(v, a, b, c, d, col);
}

/*
بتطلعلك شكل كروي/بيضوي جاهز. لو بدك قبة قنديل عريضة ومفلطحة، بس بتلعب بقيم: 
rad
*/
void TrafficSystem::addBlob(Verts& v, V3 c, V3 rad, V3 col, int st, int sl) {
    auto pt = [&](int i, int j) {
        float la = -1.5708f + 3.14159f * i / st, lo = 6.28318f * j / sl;
        return c + V3(std::cos(la) * std::cos(lo) * rad.x, std::sin(la) * rad.y, std::cos(la) * std::sin(lo) * rad.z);
    };
    for (int i = 0; i < st; i++) for (int j = 0; j < sl; j++)
        addQuad(v, pt(i, j), pt(i, j + 1), pt(i + 1, j + 1), pt(i + 1, j), col * (0.82f + 0.18f * (float)i / st));
}

void TrafficSystem::buildJellyfish(Verts& v, V3 bellCol, V3 spotCol, V3 tentCol) {
    // tentCol
    // منمرّر اللون للواجهة، بس مجسم اللوامس صار بينبنى لحاله بلون مستقل.
    (void)tentCol;
    const int stacks = 9, slices = 18;
    const float radius = 1.28f, height = 1.05f; // عرض القبة و ارتفاعها
    auto bellPt = [&](int i, int j) {
        float t = (float)i / stacks, lat = t * 1.5708f, lon = 6.28318f * j / slices;
        float ruffle = (i == 0) ? (1.0f + 0.07f * std::sin(lon * 6.0f)) : 1.0f; // "الكشكشة" أو التمويج اللي على حافة القبة من تحت
        float r = std::cos(lat) * radius * ruffle, y = std::sin(lat) * height;
        if (i == 0) y -= 0.08f * std::cos(lon * 6.0f);
        return V3(std::cos(lon) * r, y, std::sin(lon) * r);
    };

    for (int i = 0; i < stacks; i++) {
        float shade = 0.78f + 0.22f * ((float)i / stacks);
        for (int j = 0; j < slices; j++)
            addQuad(v, bellPt(i, j), bellPt(i, j + 1), bellPt(i + 1, j + 1), bellPt(i + 1, j), bellCol * shade);
    }

    addBlob(v, V3( 0.55f, 0.62f,  0.42f), V3(0.24f, 0.16f, 0.22f), spotCol, 6, 8);
    addBlob(v, V3(-0.62f, 0.50f,  0.28f), V3(0.22f, 0.15f, 0.20f), spotCol, 6, 8);
    addBlob(v, V3( 0.10f, 0.80f, -0.48f), V3(0.25f, 0.16f, 0.24f), spotCol, 6, 8);
}

// buildJellyTentacle
// إذا عدّلنا طول أو انحناء المقاطع بيتغيّر شكل اللامس ووصوله لتحت.
void TrafficSystem::buildJellyTentacle(Verts& v, V3 tentCol) {
    // segments
    // إذا عدّلنا العدد بيتغيّر تنعيم اللامس وعدد المقاطع اللي بتتحرك معه.
    const int segments = 7;
    // length
    // إذا عدّلنا الطول بيتغيّر قديش اللامس بينزل من نقطة تعليقه.
    const float length = 2.8f;
    for (int s = 0; s < segments; ++s) {
        float t0 = (float)s / segments, t1 = (float)(s + 1) / segments;
        V3 p0(0.16f * std::sin(t0 * 4.2f), -length * t0, 0.10f * std::sin(t0 * 3.2f));
        V3 p1(0.16f * std::sin(t1 * 4.2f), -length * t1, 0.10f * std::sin(t1 * 3.2f));
        float r0 = 0.085f * (1.0f - 0.72f * t0), r1 = 0.085f * (1.0f - 0.72f * t1);
        V3 shade = tentCol * (0.88f + 0.12f * (1.0f - t0));
        // crossedQuads
        // إذا عدّلنا السماكة أو اللون بيتغيّر وضوح اللامس من زوايا الكاميرا.
        addQuad(v, p0 + V3(-r0, 0, 0), p0 + V3(r0, 0, 0), p1 + V3(r1, 0, 0), p1 + V3(-r1, 0, 0), shade);
        addQuad(v, p0 + V3(0, 0, -r0), p0 + V3(0, 0, r0), p1 + V3(0, 0, r1), p1 + V3(0, 0, -r1), shade * 0.90f);
    }
}

// addBox
// إذا عدّلنا نسب التظليل بتتغيّر درجة كل وجه ووضوح شكل الصندوق.
void TrafficSystem::addBox(Verts& v, V3 center, V3 halfSize, V3 col) {
    V3 lo = center - halfSize, hi = center + halfSize;
    // topFace
    // إذا عدّلنا النسبة بيتغيّر سطوع الوجه العلوي.
    addQuad(v, V3(lo.x, hi.y, lo.z), V3(hi.x, hi.y, lo.z), V3(hi.x, hi.y, hi.z), V3(lo.x, hi.y, hi.z), col * 1.12f);
    // bottomFace
    // إذا عدّلنا النسبة بيتغيّر سطوع الوجه السفلي.
    addQuad(v, V3(lo.x, lo.y, hi.z), V3(hi.x, lo.y, hi.z), V3(hi.x, lo.y, lo.z), V3(lo.x, lo.y, lo.z), col * 0.58f);
    // sideFaces
    // إذا عدّلنا هالنسب بيتغيّر تظليل الجوانب الأربعة.
    addQuad(v, V3(lo.x, lo.y, lo.z), V3(hi.x, lo.y, lo.z), V3(hi.x, hi.y, lo.z), V3(lo.x, hi.y, lo.z), col * 0.76f);
    addQuad(v, V3(hi.x, lo.y, hi.z), V3(lo.x, lo.y, hi.z), V3(lo.x, hi.y, hi.z), V3(hi.x, hi.y, hi.z), col * 0.88f);
    addQuad(v, V3(hi.x, lo.y, lo.z), V3(hi.x, lo.y, hi.z), V3(hi.x, hi.y, hi.z), V3(hi.x, hi.y, lo.z), col * 0.96f);
    addQuad(v, V3(lo.x, lo.y, hi.z), V3(lo.x, lo.y, lo.z), V3(lo.x, hi.y, lo.z), V3(lo.x, hi.y, hi.z), col * 0.68f);
}

// buildBoatmobile
// إذا عدّلنا المقاسات هون بيتغيّر طول المركب وعرضها وارتفاعها وتفاصيلها.
void TrafficSystem::buildBoatmobile(Verts& v, V3 bodyCol, V3 trimCol) {
    // hullSlices
    // إذا عدّلنا عدد الشرائح أو دوال العرض والارتفاع بيتغيّر انحناء البدن ومكان مقدمة المركب.
    const int N = 10;
    auto section = [&](int i, float& x, float& halfWidth, float& hullBottomY) {
        float t = (float)i / N;
        x = -2.1f + 4.4f * t;
        halfWidth = (0.58f + 0.68f * std::sin(3.14159f * t)) * std::pow(1.0f - t, 0.34f);
        hullBottomY = 0.38f + 0.57f * std::pow(t, 2.8f);
    };
    for (int i = 0; i < N; ++i) {
        float x0, w0, b0, x1, w1, b1, t0 = (float)i / N, t1 = (float)(i + 1) / N;
        section(i, x0, w0, b0);
        section(i + 1, x1, w1, b1);
        // vBottom
        // إذا عدّلنا عمق حرف في بيتغيّر شكل قاع البدن وقديش بيبين كأنه على شكل حرف.
        float d0 = 0.23f * (1.0f - 0.65f * t0), d1 = 0.23f * (1.0f - 0.65f * t1);
        float ry0 = 1.10f + 0.035f * std::sin(3.14159f * t0), ry1 = 1.10f + 0.035f * std::sin(3.14159f * t1);
        V3 k0(x0, b0, 0), l0(x0, b0 + d0, -w0), r0(x0, b0 + d0, w0);
        V3 kl(x1, b1, 0), ll(x1, b1 + d1, -w1), rl(x1, b1 + d1, w1);
        V3 tl0(x0, ry0, -w0), tr0(x0, ry0, w0), tl1(x1, ry1, -w1), tr1(x1, ry1, w1);
        addQuad(v, k0, l0, ll, kl, bodyCol * 0.68f);
        addQuad(v, k0, kl, rl, r0, bodyCol * 0.76f);
        addQuad(v, l0, tl0, tl1, ll, bodyCol * 0.88f);
        addQuad(v, r0, rl, tr1, tr0, bodyCol);
        // gunwale
        // إذا عدّلنا عرض الحافة أو لونها بيتغيّر شكل الإطار اللامع حول البدن.
        addQuad(v, V3(x0, ry0, -w0 * 0.78f), tl0, tl1, V3(x1, ry1, -w1 * 0.78f), trimCol);
        addQuad(v, tr0, V3(x0, ry0, w0 * 0.78f), V3(x1, ry1, w1 * 0.78f), tr1, trimCol);
        // foreAndAftDeck
        // إذا عدّلنا هالشرط بيتغيّر طول السطح المغلق وحجم فتحة المقصورة.
        if (i < 3 || i >= 6) {
            addQuad(v, V3(x0, 1.06f, -w0 * 0.78f), V3(x1, 1.06f, -w1 * 0.78f),
                V3(x1, 1.06f, w1 * 0.78f), V3(x0, 1.06f, w0 * 0.78f), bodyCol * 0.92f);
        }
        // sternCap
        // إذا عدّلنا هالأوجه بيتغيّر إغلاق مؤخرة البدن ولونها.
        if (i == 0) {
            addQuad(v, k0, l0, tl0, tr0, bodyCol * 0.72f);
            addTri(v, k0, tr0, r0, bodyCol * 0.72f);
        }
    }
    // cockpitFloor
    // إذا عدّلنا حدود البلاط بيتغيّر عمق ومقاس المساحة الداخلية.
    addQuad(v, V3(-0.78f, 0.94f, -0.43f), V3(0.54f, 0.94f, -0.40f), V3(0.54f, 0.94f, 0.40f), V3(-0.78f, 0.94f, 0.43f), V3(0.12f, 0.16f, 0.19f));
    // wrapWindshield
    // إذا عدّلنا هالنقاط بيتغيّر ميل الزجاج وتغطية الجوانب حول المقصورة.
    V3 glass(0.38f, 0.88f, 1.0f);
    addQuad(v, V3(0.55f, 1.34f, -0.42f), V3(0.55f, 1.34f, 0.42f), V3(0.25f, 1.73f, 0.42f), V3(0.25f, 1.73f, -0.42f), glass);
    addQuad(v, V3(0.55f, 1.34f, -0.42f), V3(0.30f, 1.34f, -0.77f), V3(0.08f, 1.70f, -0.60f), V3(0.25f, 1.73f, -0.42f), glass * 0.92f);
    addQuad(v, V3(0.55f, 1.34f, 0.42f), V3(0.25f, 1.73f, 0.42f), V3(0.08f, 1.70f, 0.60f), V3(0.30f, 1.34f, 0.77f), glass * 0.92f);
    // paddedSeats
    // إذا عدّلنا المراكز أو أنصاف الأقطار بيتغيّر ترتيب المقاعد ونعومتها.
    for (float z : { -0.31f, 0.31f }) {
        addBlob(v, V3(-0.35f, 1.06f, z), V3(0.32f, 0.15f, 0.24f), V3(0.25f, 0.18f, 0.14f));
        addBlob(v, V3(-0.65f, 1.19f, z), V3(0.13f, 0.25f, 0.23f), V3(0.22f, 0.19f, 0.16f));
    }
    // steeringWheel
    // إذا عدّلنا موقع هالقطع بيتغيّر مكان المقود وارتفاعه عن المقاعد.
    addBox(v, V3(0.35f, 1.12f, 0), V3(0.045f, 0.16f, 0.045f), V3(0.16f, 0.17f, 0.18f));
    addBlob(v, V3(0.35f, 1.30f, 0), V3(0.18f, 0.035f, 0.18f), V3(0.12f, 0.14f, 0.16f));
    addBlob(v, V3(0.35f, 1.30f, 0), V3(0.055f, 0.04f, 0.055f), trimCol);
    // wheelsAndHubs
    // إذا عدّلنا نصف القطر أو البعد عن البدن بيتغيّر عرض المركب وملامسة الدواليب للأرض.
    const V3 tire(0.09f, 0.10f, 0.12f), tireRad(0.35f, 0.34f, 0.25f), chrome(0.72f, 0.78f, 0.82f);
    for (float x : { -1.25f, 1.25f }) for (float z : { -0.79f, 0.79f }) {
        addBlob(v, V3(x, 0.34f, z), tireRad, tire);
        addBlob(v, V3(x, 0.34f, z + (z > 0 ? 0.25f : -0.25f)), V3(0.18f, 0.18f, 0.06f), chrome);
    }
    // bowLights
    // إذا عدّلنا اللون أو الموضع بيتغيّر وضوح المصابيح ومكانها على جانبي المقدمة.
    // headlightHousings
    // إذا عدّلنا لون أو حجم الحواف بيتغيّر إطار المصابيح ولمعتها.
    addBlob(v, V3(1.72f, 1.08f, -0.28f), V3(0.17f, 0.15f, 0.15f), chrome);
    addBlob(v, V3(1.72f, 1.08f,  0.28f), V3(0.17f, 0.15f, 0.15f), chrome);
    addBlob(v, V3(1.72f, 1.08f, -0.28f), V3(0.14f, 0.12f, 0.13f), V3(1.0f, 0.96f, 0.60f));
    addBlob(v, V3(1.72f, 1.08f,  0.28f), V3(0.14f, 0.12f, 0.13f), V3(1.0f, 0.96f, 0.60f));
    // outboardMotorAndProp
    // إذا عدّلنا هالأبعاد بيتغيّر حجم المحرك وشكل الزعنفة والمروحة الخلفية.
    addBox(v, V3(-1.94f, 1.13f, 0), V3(0.23f, 0.38f, 0.27f), V3(0.17f, 0.20f, 0.23f));
    addBox(v, V3(-1.99f, 0.69f, 0), V3(0.13f, 0.20f, 0.18f), chrome);
    addQuad(v, V3(-2.14f, 0.34f, -0.25f), V3(-2.14f, 0.34f, 0.25f), V3(-2.14f, 0.43f, 0.18f), V3(-2.14f, 0.43f, -0.18f), chrome);
    // propellerBlades
    // إذا عدّلنا هالنقاط بيتغيّر طول واتجاه شفرتي المروحة.
    addTri(v, V3(-2.17f, 0.36f, 0), V3(-2.17f, 0.17f, -0.20f), V3(-2.17f, 0.17f, 0.20f), chrome);
    addTri(v, V3(-2.17f, 0.36f, 0), V3(-2.17f, 0.55f, 0.20f), V3(-2.17f, 0.55f, -0.20f), chrome);
}

// buildFishPedestrian
// إذا عدّلنا المراكز أو الأحجام بيتغيّر شكل السمكة وطولها وملامحها.
void TrafficSystem::buildFishPedestrian(Verts& v, V3 skinCol, V3 shirtCol) {
    // shirtTorso
    // إذا عدّلنا هالأبعاد بيتغيّر حجم القميص ومكان بداية الجسم فوق الرجلين.
    addBlob(v, V3(0, 1.0f, 0), V3(0.31f, 0.35f, 0.31f), shirtCol);
    // fishHead
    // إذا عدّلنا هالشكل بيتغيّر حجم الرأس وارتفاع أعلى السمكة.
    addBlob(v, V3(0, 1.70f, 0), V3(0.43f, 0.48f, 0.40f), skinCol);
    addBlob(v, V3(0.29f, 1.57f, 0), V3(0.24f, 0.20f, 0.27f), skinCol * 1.06f);
    // fishEyes
    // إذا عدّلنا مواضع العينين بيتغيّر اتجاه نظرة السمكة وبروزها.
    for (float z : { -0.20f, 0.20f }) {
        addBlob(v, V3(0.34f, 1.91f, z), V3(0.14f, 0.16f, 0.12f), V3(0.98f, 0.96f, 0.88f));
        addBlob(v, V3(0.46f, 1.90f, z), V3(0.06f, 0.08f, 0.065f), V3(0.035f, 0.04f, 0.055f));
    }
    // dorsalAndTailFins
    // إذا عدّلنا رؤوس المثلثات بيتغيّر شكل الزعنفة وامتداد الذيل.
    addTri(v, V3(-0.20f, 2.04f, -0.12f), V3(-0.32f, 2.30f, -0.12f), V3(0.10f, 2.08f, -0.12f), skinCol * 0.82f);
    addTri(v, V3(-0.20f, 2.04f, 0.12f), V3(0.10f, 2.08f, 0.12f), V3(-0.32f, 2.30f, 0.12f), skinCol * 0.82f);
    addTri(v, V3(-0.35f, 1.52f, -0.05f), V3(-0.78f, 1.78f, -0.05f), V3(-0.75f, 1.28f, -0.05f), skinCol * 0.78f);
    addTri(v, V3(-0.35f, 1.52f, 0.05f), V3(-0.75f, 1.28f, 0.05f), V3(-0.78f, 1.78f, 0.05f), skinCol * 0.78f);
    // sideFins
    // إذا عدّلنا البروز بيتغيّر عرض السمكة وشكل زعانفها الجانبية.
    addBlob(v, V3(-0.03f, 1.48f, -0.34f), V3(0.12f, 0.21f, 0.13f), skinCol * 0.86f);
    addBlob(v, V3(-0.03f, 1.48f, 0.34f), V3(0.12f, 0.21f, 0.13f), skinCol * 0.86f);
}

// buildPedLimb
// إذا عدّلنا الامتداد لتحت بيتغيّر طول الرجل ومدى وصولها للأرض.
void TrafficSystem::buildPedLimb(Verts& v, V3 col) {
    addBlob(v, V3(0, -0.30f, 0), V3(0.13f, 0.30f, 0.13f), col);
    addBlob(v, V3(0.10f, -0.58f, 0), V3(0.18f, 0.07f, 0.13f), col * 0.72f);
}

    void TrafficSystem::upload(Mesh& m, const Verts& v) {
        m.count = static_cast<int>(v.size() / 6); // بيحسب عدد النقاط بقسمة طول القائمة على 6 
        glGenVertexArrays(1, &m.vao); glGenBuffers(1, &m.vbo); //بيحجز رقمين جداد بكرت الشاشة
        glBindVertexArray(m.vao); glBindBuffer(GL_ARRAY_BUFFER, m.vbo); 
        glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW); //بينسخ كل الأرقام من الرام لكرت الشاشة، وبخبره {إن نقاط القنديل ثابتة ما رح نعدلها كل شوي}
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        /*
        glVertexAttribPointer
        وظيفته: بتشرح لكرت الشاشة كيف يفصّل طابور الأرقام (وين الموقع، وين اللون، وكم يقفز بين نقطة ونقطة).
        فايدته: بدونها كرت الشاشة بيشوف الأرقام كتلة وحدة بلا معنى.
         شو بيصير إذا مو موجود: الشيدر ما بيعرف يقرأ لا موقع ولا لون.
         الضرر من غيابه: يا ما بيظهر المجسم، يا بيطلع مشوّه ومفجّر عالشاشة .
        */
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1); glBindVertexArray(0);
    }

    void TrafficSystem::drawAt(int modelLoc, const Mesh& m, const glm::mat4& mat) const {
        /*
        const glm::mat4& mat
         مصفوفة التحويل 4×4 اللي فيها مكان القنديل، دورانه، وحجمه بهاللحظة.
        */
        
        /*
         const Mesh& m
         مجسم القنديل اللي بدنا نرسمه
        */

        /*
        modelLoc
        عنوان (رقم باب) متغير المصفوفة الموجود بقلب الشيدر
        */

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(mat));
        glBindVertexArray(m.vao); glDrawArrays(GL_TRIANGLES, 0, m.count);
    }

    void TrafficSystem::init() {
        //ألوان القبة للـ 3 أنواع قناديل 
        const V3 jBell[3] = { V3(0.98f, 0.50f, 0.80f), V3(0.70f, 0.48f, 0.98f), V3(0.38f, 0.86f, 0.98f) };
        //ألوان القبة للـ 3 أنواع قناديل
        const V3 jSpot[3] = { V3(0.82f, 0.18f, 0.56f), V3(0.46f, 0.18f, 0.80f), V3(0.14f, 0.58f, 0.84f) };
        //ألوان الخيوط لكل نوع
        const V3 jTent[3] = { V3(0.98f, 0.70f, 0.90f), V3(0.82f, 0.66f, 1.00f), V3(0.64f, 0.94f, 1.00f) };


        /*
            (jv) 
            قائمة نقاط مؤقتة بتنخلق بقلب كل لفة لتجميع قنديل واحد ورفعه، وبعدين بتنحذف تلقائياً من الرام. 
            بتلف 3 مرات؛ بكل لفة بتعمل قائمة فاضية jv
            بتبني فيها قنديل من الطقم i
            وبترفعه لكرت الشاشة داخل jellies[i].
        */
        for (int i = 0; i < 3; i++) { Verts jv; buildJellyfish(jv, jBell[i], jSpot[i], jTent[i]); upload(jellies[i], jv); }
        // jellyTentacleMeshes
        // إذا عدّلنا عدد اللفات بيتغيّر عدد ألوان مجسمات اللوامس المرفوعة.
        for (int i = 0; i < 3; ++i) { Verts tv; buildJellyTentacle(tv, jTent[i]); upload(jellyTentacles[i], tv); }
        //بتعبّي بطاقات 6 قناديل رح يظهروا بالمشهد
        jellyConfigs = {
            { -18.0f, 18.0f, -12.0f, 12.0f,  8.0f, 0.22f, 0.0f, 1.05f, 0 },
            {  16.0f, 22.0f, -14.0f, 14.0f,  7.0f, 0.19f, 1.4f, 0.95f, 1 },
            {   2.0f, 25.0f, -20.0f, 16.0f,  9.0f, 0.16f, 2.8f, 1.15f, 2 },
            {  36.0f, 19.0f,   4.0f, 10.0f,  9.0f, 0.21f, 3.7f, 0.90f, 0 },
            { -42.0f, 21.0f,   2.0f, 11.0f, 10.0f, 0.18f, 4.9f, 1.00f, 2 },
            {   0.0f, 16.0f,  26.0f, 18.0f,  8.0f, 0.20f, 5.8f, 0.92f, 1 },
            //....
            { -15.0f, 10.0f, -12.0f, 12.0f,  8.0f, 0.25f, 0.0f, 1.05f, 0 },
            {  10.0f, 2.0f, -14.0f, 14.0f,  7.0f, 0.29f, 1.4f, 0.95f, 1 },
            {   8.0f, 20.0f, -20.0f, 16.0f,  9.0f, 0.12f, 2.8f, 1.15f, 2 },
            {  30.0f, 16.0f,   4.0f, 10.0f,  9.0f, 0.15f, 3.7f, 0.90f, 0 },
            { -50.0f, 24.0f,   2.0f, 11.0f, 10.0f, 0.17f, 4.9f, 1.00f, 2 },

        };

        // boatColors
        // إذا عدّلنا هالألوان بيتغيّر شكل كل نوع من المركبات.
        const V3 boatBody[3] = { V3(0.88f, 0.16f, 0.12f), V3(0.08f, 0.58f, 0.56f), V3(0.48f, 0.20f, 0.72f) };
        const V3 boatTrim[3] = { V3(1.0f, 0.78f, 0.16f), V3(0.90f, 0.92f, 0.86f), V3(1.0f, 0.48f, 0.12f) };
        // boatMeshes
        // إذا عدّلنا عدد اللفات بيتغيّر عدد الأنواع المبنية والمرفوعة لكرت الشاشة.
        for (int i = 0; i < 3; i++) { Verts bv; buildBoatmobile(bv, boatBody[i], boatTrim[i]); upload(boats[i], bv); }
        // boatInstances
        // إذا عدّلنا القيم بيتغيّر مسار المركبات وسرعتها وتوقيت تمايلها ونوعها.
        boatInstances = {
            { -50.0f,  6.0f, 7.5f,  1.0f, 0.0f, 0 }, {  15.0f,  6.0f, 9.0f,  1.0f, 1.7f, 1 },
            {  80.0f,  6.0f, 8.2f,  1.0f, 3.2f, 2 }, { -20.0f, 12.0f, 8.0f, -1.0f, 0.8f, 1 },
            {  45.0f, 12.0f, 7.2f, -1.0f, 2.4f, 2 }, { 110.0f, 12.0f, 9.5f, -1.0f, 4.6f, 0 }
        };

        // pedestrianColors
        // إذا عدّلنا هالألوان بيتغيّر لون جلد وقميص كل نوع من المواطنين.
        const V3 fishSkin[3] = { V3(0.96f, 0.70f, 0.18f), V3(0.92f, 0.48f, 0.40f), V3(0.30f, 0.72f, 0.82f) };
        const V3 fishShirt[3] = { V3(0.12f, 0.42f, 0.82f), V3(0.82f, 0.18f, 0.22f), V3(0.48f, 0.22f, 0.68f) };
        // pedestrianMeshes
        // إذا عدّلنا عدد اللفات بيتغيّر عدد نماذج السمك اللي منبنيها.
        for (int i = 0; i < 3; ++i) { Verts pv; buildFishPedestrian(pv, fishSkin[i], fishShirt[i]); upload(pedBody[i], pv); }
        Verts legVerts; buildPedLimb(legVerts, V3(0.18f, 0.20f, 0.24f)); upload(pedLeg, legVerts);
        // pedestrianInstances
        // إذا عدّلنا المواقع أو السرعات بيتغيّر توزيع المشاة واتجاه خطواتهم عالرصيفين.
        pedestrians = {
            { -50.0f,  2.4f, 1.8f,  1.0f, 0.0f, 0 }, {  -5.0f,  2.4f, 2.2f, -1.0f, 1.3f, 1 },
            {  50.0f,  2.4f, 2.6f,  1.0f, 2.4f, 2 }, { 105.0f,  2.4f, 2.0f, -1.0f, 3.7f, 0 },
            { -30.0f, 15.6f, 2.4f, -1.0f, 0.8f, 1 }, {  20.0f, 15.6f, 1.9f,  1.0f, 1.9f, 2 },
            {  70.0f, 15.6f, 2.5f, -1.0f, 3.0f, 0 }, { 115.0f, 15.6f, 2.1f,  1.0f, 4.2f, 1 }
        };
    }

    void TrafficSystem::update(float deltaTime) {
        clock += glm::min(deltaTime, 0.05f);
        // boatMotion
        // إذا عدّلنا السرعات أو حدود الطريق بيتغيّر توقيت مرور المركبات ومكان ظهورها من جديد.
        const float dt = glm::min(deltaTime, 0.05f);
        for (auto& b : boatInstances) {
            b.x += b.dir * b.speed * dt;
            if (b.dir > 0.0f && b.x > 130.0f) b.x = -62.0f;
            if (b.dir < 0.0f && b.x < -62.0f) b.x = 130.0f;
        }
        // pedestrianMotion
        // إذا عدّلنا السرعة أو الحدّين بيتغيّر مشي السمك ومكان انعطافه.
        for (auto& p : pedestrians) {
            p.x += p.dir * p.speed * dt;
            if (p.x > 125.0f || p.x < -60.0f) p.dir = -p.dir;
        }
    }

        void TrafficSystem::draw(unsigned int program) const {
        // جلب عناوين الشيدر — لا تعدل الأسماء إلا لو غيرتها بملف الشيدر نفسه
        int modelLoc = glGetUniformLocation(program, "model"), alphaLoc = glGetUniformLocation(program, "alpha");
        // opaqueBoatPass
        // إذا نقلنا هالقسم بعد القناديل بتصير المركبات ضمن تمرير الشفافية بدل الرسم المعتم.
        glDepthMask(GL_TRUE); glUniform1f(alphaLoc, 1.0f);
        for (const auto& b : boatInstances) {
            // boatBobAndHeading
            // إذا عدّلنا هالقيم بيتغيّر تمايل المركب واتجاه مقدمته.
            float y = 0.55f + std::sin(clock * 4.5f + b.bobPhase) * 0.03f;
            float yaw = (b.dir > 0.0f) ? 0.0f : 3.14159265f;
            glm::mat4 m = glm::translate(glm::mat4(1.0f), V3(b.x, y, b.z));
            m = glm::rotate(m, yaw, V3(0, 1, 0));
            drawAt(modelLoc, boats[b.meshIdx], m);
        }
        // pedestrianOpaquePass
        // إذا نقلنا هالقسم بعد القناديل بتصير أجسام المشاة ضمن التمرير الشفاف.
        for (const auto& p : pedestrians) {
            // pedestrianBob
            // إذا عدّلنا التردد أو الارتفاع بيتغيّر نطّ المشاة مع خطواتهم.
            float y = 0.58f + std::abs(std::sin(clock * 7.0f + p.walkPhase)) * 0.08f;
            float yaw = (p.dir > 0.0f) ? 0.0f : 3.14159265f;
            glm::mat4 m = glm::translate(glm::mat4(1.0f), V3(p.x, y, p.z));
            m = glm::rotate(m, yaw, V3(0, 1, 0));
            drawAt(modelLoc, pedBody[p.meshIdx], m);
            // swingingLegs
            // إذا عدّلنا الزاوية أو التوقيت بيتغيّر تناوب حركة الرجلين.
            float swing = std::sin(clock * 7.0f + p.walkPhase) * 0.5f;
            for (int leg = 0; leg < 2; ++leg) {
                float z = leg == 0 ? -0.16f : 0.16f;
                glm::mat4 legM = glm::translate(m, V3(0, 0.65f, z));
                legM = glm::rotate(legM, leg == 0 ? swing : -swing, V3(0, 0, 1));
                drawAt(modelLoc, pedLeg, legM);
            }
        }
        // الشفافية (0.58f): لو كبرتها لـ 1.0 بصيروا معتمين، لو صغرتها لـ 0.2 بصيروا شبه مخفيين
        glDepthMask(GL_FALSE); glUniform1f(alphaLoc, 0.58f);

        for (const auto& j : jellyConfigs) {
            // مسار السباحة الأفقي — لو بدلت cos و sin بين x و z بينعكس اتجاه الدوران
            float t = clock * j.speed + j.phase, x = j.cx + std::cos(t) * j.rx, z = j.cz + std::sin(t) * j.rz;
            // سرعة النبضة (2.4f): لو كبرتها بينبض القنديل أسرع كأنه عم يسبح بحماس، لو صغرتها بصير هادي
            float pulse = std::sin(clock * 2.4f + j.phase);
            // الطلوع والنزول: (0.9f) سرعة العوم، (2.4f) مسافة الطلوع والنزول، (0.35f) قوة الهزة مع كل نبضة
            float y = j.baseY + std::sin(clock * 0.9f + j.phase) * 2.4f + pulse * 0.35f;
            // قوة التمدد المطاطي: (0.08f) تمدد العرض، (0.07f) انضغاط الطول — لو كبرتهم لـ 0.20f بصير كرتوني جداً
            float sx = j.scale * (1.0f + pulse * 0.08f), sy = j.scale * (1.0f - pulse * 0.07f);
            // نقل القنديل لموقعه الحالي (x, y, z) — لازم يضل قبل التدوير والتحجيم
            glm::mat4 m = glm::translate(glm::mat4(1.0f), V3(x, y, z));
            // الميلان يمين ويسار: (0.7f) سرعة التمايل، (0.15f) زاوية الميلان — لو كبرتها بيميل أكتر، ولو حطيتها 0 بضل واقف دغري
            m = glm::rotate(m, std::sin(clock * 0.7f + j.phase) * 0.15f, V3(0, 0, 1));
            // تطبيق التحجيم المطاطي والرسم — لو بدلت sx و sy بتتغير جهة الانضغاط
            drawAt(modelLoc, jellies[j.meshIdx], glm::scale(m, V3(sx, sy, sx)));
            // independentTentacles
            // إذا عدّلنا السرعات أو الزوايا بيتغيّر تمايل كل لامس لحاله من دون نبض الجرس.
            for (int k = 0; k < 6; ++k) {
                float ang = k * 6.28318f / 6.0f;
                glm::mat4 tentM = glm::scale(m, V3(j.scale, j.scale, j.scale));
                tentM = glm::translate(tentM, V3(std::cos(ang) * 0.56f, 0.05f, std::sin(ang) * 0.56f));
                float swayZ = std::sin(clock * 3.2f + j.phase + k * 1.1f) * 0.28f;
                float swayX = std::cos(clock * 2.6f + j.phase + k * 0.9f) * 0.20f;
                tentM = glm::rotate(tentM, swayZ, V3(0, 0, 1));
                tentM = glm::rotate(tentM, swayX, V3(1, 0, 0));
                drawAt(modelLoc, jellyTentacles[j.meshIdx], tentM);
            }
        }

        // إرجاع الحالة للوضع الطبيعي — إياك تحذف هالسطر وإلا باقي بيوت اللعبة بتصير شفافة وبتفوت ببعض!
        glUniform1f(alphaLoc, 1.0f); glDepthMask(GL_TRUE); glBindVertexArray(0);
    }

    //فحص الاصطدام
    bool TrafficSystem::checkPlayerHit(float& camX, float& camZ) {
        // collisionSizes
        // إذا عدّلنا هالقيم بيتغيّر حجم منطقة التصادم حول المركبة واللاعب.
        const float halfLen = 2.2f, halfWid = 1.05f, playerRad = 0.6f;
        // eachBoat
        // إذا عدّلنا المرور على القائمة بيتغيّر فحص التصادم مع المركبات الموجودة.
        for (const auto& b : boatInstances) {
            // relativeOffset
            // إذا عدّلنا هالحساب بيتغيّر قياس بُعد اللاعب عن كل مركبة.
            const float dx = camX - b.x, dz = camZ - b.z;
            // hitBounds
            // إذا عدّلنا الحدود بيتغيّر مدى اقتراب اللاعب قبل تسجيل الاصطدام.
            if (std::abs(dx) < halfLen + playerRad && std::abs(dz) < halfWid + playerRad) {
                // sidePush
                // إذا عدّلنا مسافة الإزاحة بيتغيّر بُعد اللاعب بعد إبعاده عن المركبة.
                camZ = (dz >= 0.0f) ? (b.z + halfWid + playerRad + 0.2f) : (b.z - halfWid - playerRad - 0.2f);
                return true;
            }
        }
        // pedestrianCollision
        // إذا عدّلنا نصف القطر أو دفعة الإبعاد بيتغيّر مجال الاصطدام وبعد اللاعب عن السمكة.
        const float radius = 1.0f;
        for (const auto& p : pedestrians) {
            float dx = camX - p.x, dz = camZ - p.z;
            float distance = std::sqrt(dx * dx + dz * dz);
            if (distance < radius) {
                if (distance < 0.001f) { dx = 1.0f; dz = 0.0f; }
                float push = radius - distance + 0.1f;
                float invDistance = distance > 0.001f ? 1.0f / distance : 1.0f;
                camX += dx * invDistance * push;
                camZ += dz * invDistance * push;
                return true;
            }
        }
        return false;
    }

    TrafficSystem::~TrafficSystem() {
        for (int i = 0; i < 3; i++) {
            glDeleteVertexArrays(1, &jellies[i].vao); glDeleteBuffers(1, &jellies[i].vbo);
            // jellyTentacleGpuCleanup
            // إذا حذفنا هالسطرين بتضل ذاكرة مجسمات اللوامس محجوزة بعد إغلاق النظام.
            glDeleteVertexArrays(1, &jellyTentacles[i].vao); glDeleteBuffers(1, &jellyTentacles[i].vbo);
            // boatGpuCleanup
            // إذا حذفنا هالسطرين بتضل ذاكرة مجسمات المركبات محجوزة بعد إغلاق النظام.
            glDeleteVertexArrays(1, &boats[i].vao); glDeleteBuffers(1, &boats[i].vbo);
            // pedestrianGpuCleanup
            // إذا حذفنا هالسطرين بتضل ذاكرة أجسام المشاة محجوزة بعد إغلاق النظام.
            glDeleteVertexArrays(1, &pedBody[i].vao); glDeleteBuffers(1, &pedBody[i].vbo);
        }
        // legGpuCleanup
        // إذا حذفنا هالسطرين بتضل ذاكرة مجسم الرجل محجوزة بعد إغلاق النظام.
        glDeleteVertexArrays(1, &pedLeg.vao); glDeleteBuffers(1, &pedLeg.vbo);
    }
