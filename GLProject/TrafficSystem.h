#pragma once

#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>

class TrafficSystem {
private:
    using Verts = std::vector<float>;
    using V3 = glm::vec3;

    //vao
    // رقم الحافظة يلي بتوصف شكل البيانيات 
    //(مواقع + الوان)
    //رقم الذاكرة بكرت الشاشة يلي مخزّن فيها نقاط المثلثات. vbo
    //count عدد النقاط يلي رح يرسمها كرت الشاشة
    struct Mesh { unsigned int vao = 0, vbo = 0; int count = 0; };

    // قالب إعدادات قنديل البحر (JellyCfg):
    // cx, cz  : مركز مسار السباحة (يمين/يسار وللقدام/لورا)
    // baseY   : الارتفاع الأساسي اللي بيطلع وبينزل حواليه
    // rx, rz  : نصف قطر المسار (بيحدد المسار دائري أو بيضوي)
    // speed   : سرعة حركة القنديل بالمسار
    // phase   : نقطة البداية/فرق التوقيت (حتى ما يتحركوا سوا كأنهم روبوتات)
    // scale   : حجم القنديل (تكبير أو تصغير)
    // meshIdx : رقم مجسم القنديل بمصفوفة المجسمات
    struct JellyCfg { float cx, baseY, cz, rx, rz, speed, phase, scale; int meshIdx; };

    Mesh jellies[3];
    // jellyTentacles
    // إذا عدّلنا العدد هون بيتغيّر عدد أنواع مجسمات اللوامس اللي منرفعها.
    Mesh jellyTentacles[3];
    std::vector<JellyCfg> jellyConfigs;
    float clock = 0.0f;

    // BoatInstance: x, z, speed, dir, bobPhase, meshIdx
    // إذا عدّلنا القيم هون بيتغيّر مكان المركب واتجاهه وسرعته وتوقيته ونوع مجسمه.
    struct BoatInstance { float x, z, speed, dir, bobPhase; int meshIdx; };

    // boats
    // إذا غيّرنا العدد هون لازم نطابقه مع أنواع مجسمات المركبات اللي منبنيها.
    Mesh boats[3];

    // boatInstances
    // إذا عدّلنا القائمة هون بيتغيّر عدد المركبات ومعلومات كل مركبة.
    std::vector<BoatInstance> boatInstances;

    // PedestrianInstance: x, z, speed, dir, walkPhase, meshIdx
    // إذا عدّلنا القيم هون بيتغيّر مكان المشاة وسرعتهم واتجاههم وتوقيت خطواتهم.
    struct PedestrianInstance { float x, z, speed, dir, walkPhase; int meshIdx; };

    // pedBody
    // إذا عدّلنا العدد هون بيتغيّر عدد ألوان وأنواع أجسام السمك المتاحة.
    Mesh pedBody[3];

    // pedLeg
    // إذا عدّلنا المجسم هون بيتغيّر شكل رجل كل المشاة المتحركة.
    Mesh pedLeg;

    // pedestrians
    // إذا عدّلنا القائمة هون بيتغيّر عدد المشاة ومعلومات حركة كل واحد.
    std::vector<PedestrianInstance> pedestrians;

    // addBox
    // إذا عدّلنا المعاملات هون بيتغيّر مكان الصندوق وحجمه ولونه.
    void addBox(Verts& v, V3 center, V3 halfSize, V3 col);

    // buildBoatmobile
    // إذا عدّلنا الألوان أو البناء هون بيتغيّر شكل المركبة وتفاصيلها.
    void buildBoatmobile(Verts& v, V3 bodyCol, V3 trimCol);

    // buildFishPedestrian
    // إذا عدّلنا الألوان أو تفاصيل البناء هون بيتغيّر شكل المواطن السمكة.
    void buildFishPedestrian(Verts& v, V3 skinCol, V3 shirtCol);

    // buildPedLimb
    // إذا عدّلنا اللون أو شكل الطرف هون بيتغيّر شكل رجل المشاة.
    void buildPedLimb(Verts& v, V3 col);

    // إضافة مثلث واحد ملون (3 نقاط + لون) لقائمة النقاط
    void addTri(Verts& v, V3 a, V3 b, V3 c, V3 col);

    // إضافة مربع/رباعي ملون (4 نقاط + لون) عبر تقسيمه لمثلثين
    void addQuad(Verts& v, V3 a, V3 b, V3 c, V3 d, V3 col);

    // رسم شكل كروي أو بيضوي (المركز، أنصاف الأقطار، اللون، وعدد الحلقات والشرائح لنعومة الشكل)
    void addBlob(Verts& v, V3 c, V3 rad, V3 col, int st = 9, int sl = 14);

    // تجميع مجسم الجرس والبقع، واللوامس إلها مجسم منفصل.
    void buildJellyfish(Verts& v, V3 bellCol, V3 spotCol, V3 tentCol);

    // buildJellyTentacle
    // إذا عدّلنا اللون أو الانحناء هون بيتغيّر شكل اللامس المنفصل.
    void buildJellyTentacle(Verts& v, V3 tentCol);

    // رفع قائمة النقاط من الرام إلى كرت الشاشة وحفظ أرقام الحافظات بقلب المجسم
    void upload(Mesh& m, const Verts& v);

    // رسم مجسم واحد بمكان وحجم ودوران معيّن باستخدام مصفوفة التحويل
    void drawAt(int modelLoc, const Mesh& m, const glm::mat4& mat) const;

public:
    // تهيئة النظام مرة وحدة بالبداية (بناء القناديل الـ 3 ورفعهم وتجهيز مواقعهم)
    void init();

    // تحديث الساعة وحركة القناديل بكل فريم حسب الوقت اللي مر
    void update(float deltaTime);

    // رسم كل القناديل بالمشهد بكل فريم باستخدام برنامج الشيدر
    void draw(unsigned int program) const;

    // فحص إذا اللاعب (الكاميرا) خبط بقنديل، وتعديل موقعه إذا صار اصطدام (ترجع صح أو خطأ)
    bool checkPlayerHit(float& camX, float& camZ);

    // المدمّر: بيتنفذ تلقائياً عند إغلاق البرنامج لتنظيف ذاكرة كرت الشاشة
    ~TrafficSystem();
};
