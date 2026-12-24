// Compiled into the game, not GodotSharp. This is a base type, not an attachable script.
using System;
using Godot;

namespace RebotEngine
{
    /// <summary>Serialize a supported field or property and expose it to the Inspector.</summary>
    [AttributeUsage(AttributeTargets.Field | AttributeTargets.Property)]
    public sealed class RebotFieldAttribute : Attribute { }

    /// <summary>Begin an Inspector group at an exported field or property.</summary>
    [AttributeUsage(AttributeTargets.Field | AttributeTargets.Property)]
    public sealed class RebotHeaderAttribute : Attribute
    {
        public string Name { get; }
        public RebotHeaderAttribute(string name) => Name = name;
    }

    /// <summary>Export a numeric member with limits for the Inspector, not a runtime clamp.</summary>
    [AttributeUsage(AttributeTargets.Field | AttributeTargets.Property)]
    public sealed class RebotRangeAttribute : Attribute
    {
        public double Minimum { get; }
        public double Maximum { get; }
        public double? Step { get; }

        public RebotRangeAttribute(double minimum, double maximum)
        {
            Minimum = minimum;
            Maximum = maximum;
        }

        public RebotRangeAttribute(double minimum, double maximum, double step) : this(minimum, maximum)
        {
            Step = step;
        }
    }

    /// <summary>A scene component driven by the main-thread SceneTree lifecycle.</summary>
    public abstract partial class RebotBehaviour : Node
    {
        private bool _enabled = true;
        private bool _awakened;
        private bool _entered;
        private bool _hostDisabled;
        private bool _active;
        private bool _started;
        private bool _destroyed;
        private bool _latePending;
        private float _lateDelta;

        /// <summary>Stop this component's callbacks without pausing its children.</summary>
        [Export]
        public bool Enabled
        {
            get => _enabled;
            set
            {
                if (_enabled == value || _destroyed)
                    return;

                _enabled = value;
                RefreshActivation();
            }
        }

        /// <summary>Lower values run first within a process group, for both idle and physics.</summary>
        public int ExecutionOrder
        {
            get => ProcessPriority;
            set
            {
                ProcessPriority = value;
                ProcessPhysicsPriority = value;
            }
        }

        public virtual void Awake() { }
        public virtual void OnEnable() { }
        public virtual void Start() { }
        public virtual void FixedUpdate(float fixedDeltaTime) { }
        public virtual void Update(float deltaTime) { }
        public virtual void LateUpdate(float deltaTime) { }
        public virtual void OnDisable() { }
        public virtual void OnDestroy() { }

        public sealed override void _EnterTree()
        {
            if (!_awakened)
            {
                _awakened = true;
                // Changing Enabled inside Awake must not interrupt initialization.
                Awake();
            }

            _hostDisabled = false;
            for (Node current = this; current != null; current = current.GetParent())
            {
                if (current.ProcessMode == ProcessModeEnum.Inherit)
                    continue;
                _hostDisabled = current.ProcessMode == ProcessModeEnum.Disabled;
                break;
            }
            _entered = true;
            RefreshActivation();
        }

        public sealed override void _Ready()
        {
            // Node automatically enables overridden process methods just before _Ready.
            SetProcess(_active);
            SetPhysicsProcess(_active);
        }

        public sealed override void _ExitTree()
        {
            _entered = false;
            RefreshActivation();
        }

        public sealed override void _Notification(int what)
        {
            if (what == NotificationDisabled || what == NotificationEnabled)
            {
                _hostDisabled = what == NotificationDisabled;
                RefreshActivation();
                return;
            }
            if (what != NotificationPredelete || _destroyed)
                return;

            // Freeing an attached node may notify it before it exits the tree.
            _destroyed = true;
            try
            {
                RefreshActivation();
            }
            finally
            {
                if (_awakened)
                    OnDestroy();
            }
        }

        private void RefreshActivation()
        {
            bool next = _entered && !_hostDisabled && _enabled && !_destroyed && !IsQueuedForDeletion();
            if (next == _active)
                return;

            _active = next;
            _latePending = false;
            SetProcess(next);
            SetPhysicsProcess(next);
            if (next)
                OnEnable();
            else
                OnDisable();
        }

        private bool BeginTick()
        {
            if (!_active || IsQueuedForDeletion())
                return false;

            if (!_started)
            {
                _started = true;
                Start();
                return _active && !IsQueuedForDeletion();
            }

            return true;
        }

        public sealed override void _PhysicsProcess(double delta)
        {
            if (BeginTick())
                FixedUpdate((float)delta);
        }

        public sealed override void _Process(double delta)
        {
            if (!BeginTick())
                return;

            _lateDelta = (float)delta;
            _latePending = true;
            Update(_lateDelta);
            // SceneTree flushes deferred calls after the idle process pass. A disable
            // (even followed by a re-enable) cancels this activation's pending work.
            if (_latePending && !IsQueuedForDeletion())
                CallDeferred(MethodName.DispatchRebotLateUpdate);
        }

        private void DispatchRebotLateUpdate()
        {
            if (!_latePending)
                return;

            _latePending = false;
            if (_active && !IsQueuedForDeletion() && CanProcess())
                LateUpdate(_lateDelta);
        }
    }
}
