namespace dice { namespace hfe { namespace world {
class Mesh;
struct LodList {
    Mesh** begin;
    Mesh** end;
    char unknown[24];
};

class CollisionMeshTemplate {
    int unknown;
    LodList* levels;
public:
    Mesh* getValidLodRaw(int group, int index);
};

Mesh* CollisionMeshTemplate::getValidLodRaw(int group, int index)
/* recon:target */ { return 0; } /* end:target */
} } }
