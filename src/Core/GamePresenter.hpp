#pragma once

#include "../Gameplay/GameSession.hpp"
#include "../Presentation/AttackerFeedback.hpp"
#include "../Audio/AudioSystem.hpp"
#include "../Presentation/GameplayEventPublisher.hpp"
#include "../Presentation/ParticleEffectSystem.hpp"
#include "../Presentation/TargetDamageFeedback.hpp"
#include "../Presentation/WorldSnapshot.hpp"
#include "../Presentation/WorldSnapshotRequest.hpp"
#include "../Rendering/RenderScene.hpp"
#include "../Rendering/WorldDebugRenderer.hpp"
#include "../Rendering/WorldRenderer.hpp"
#include "../UI/WorldUiRenderer.hpp"

#include <SFML/Graphics/RenderTarget.hpp>

// Coordinates the read-only simulation-to-presentation boundary. It builds
// immutable snapshots and owns the presentation-only publisher that fans
// confirmed gameplay facts out to read-model listeners.
class GamePresenter
{
public:
    void reset();
    [[nodiscard]] bool initialize(Rendering::RenderScene scene);

    void update(
        float dt,
        const Gameplay::GameSession& session);
    void rebuild(const Gameplay::GameSession& session);
    void draw(
        sf::RenderTarget& target,
        float presentationTime,
        const World::GameWorld& world,
        bool showDebug) const;

    [[nodiscard]] int scenePixelWidth(
        const World::GameWorld& world) const;
    [[nodiscard]] int scenePixelHeight(
        const World::GameWorld& world) const;
    [[nodiscard]] const Presentation::WorldSnapshot& snapshot() const;

    // The immutable render scene holds the entity prefabs (including UI
    // controls) that world hit testing consumes.
    [[nodiscard]] const Rendering::RenderScene& scene() const;

    // Lets an external owner (e.g. the application's screen UI) react to
    // confirmed resource deposits without polling the stockpile each frame.
    void subscribeDeposited(
        Presentation::GameplayEventPublisher::DepositedHandler handler);

private:    [[nodiscard]] static Presentation::WorldSnapshotRequest
    snapshotRequest(const Gameplay::GameSession& session);

    // Samples the run-animation clock: every entity that is walking right now
    // (MotionState::Moving), with position and foot-strike phase. Generic by
    // design - the audio service treats every moving source identically, so no
    // entity kind is hard-coded.
    [[nodiscard]] std::vector<Presentation::FootstepInput> collectFootsteps() const;

    // Samples the worker interact-animation clock: every pawn that is in the
    // Interacting sub-phase right now, with the worker animation timer and its
    // job (Lumberjack -> Chop, Miner -> Mine). The timer wrap fires a strike
    // sound at the exact frame a new chop/pickaxe animation begins.
    [[nodiscard]] std::vector<Presentation::WorkStrikeInput> collectWorkStrikes() const;

    // Samples the action-animation clock: every entity currently in the
    // Attacking action state, with the kind that picks the weapon clip set and
    // the variant paired to the swing. The transition into Attacking fires the
    // swing sound at the first frame of the attack animation.
    [[nodiscard]] std::vector<Presentation::SwingInput> collectSwingAttacks() const;

    void publishEvents(const Gameplay::GameplayEventBuffer& events) const;

    Presentation::GameplayEventPublisher m_publisher;
    // One subscriber per actor role: the attacker reacts to the mid-swing
    // impact; the target reacts to confirmed damage; audio plays the swing
    // sound; particles react to defeat.
    Presentation::AttackerFeedback m_attackerFeedback;
    Presentation::TargetDamageFeedback m_targetDamageFeedback;
    Presentation::AudioSystem m_audio;
    Presentation::ParticleEffectSystem m_particles;
    Rendering::WorldRenderer m_renderer;
    Rendering::WorldDebugRenderer m_debugRenderer;
    UI::WorldUiRenderer m_worldUiRenderer;
    Presentation::WorldSnapshot m_snapshot;
};