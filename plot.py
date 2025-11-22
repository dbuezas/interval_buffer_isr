import plotly.graph_objects as go
import plotly.io as pio
import numpy as np

TIMER_TICKS_PER_FRAME = 2_000
stepsPerMs_to_mmPerS = 1000 / 80



def get_step_velocities(timings: np.ndarray) -> np.ndarray:
    # timings are the times (in frames) when each step happens
    diff = np.diff([0, *timings])
    return 1.0 / diff


def plot(target_pos, intervals, dirs):
    # ------------------ global / template ------------------
    pio.templates.default = pio.templates["plotly_dark"]
    pio.templates.default.layout.height = 400
    # pio.templates.default.layout.xaxis.dtick = 1
    pio.templates.default.layout.xaxis.gridcolor = "#999"
    pio.templates.default.layout.yaxis.gridcolor = "#999"
    pio.templates.default.layout.xaxis.range = [0, len(target_pos)]

    done_marker = dict(size=5, symbol="x-thin", color="rgba(0,0,0,0)",line=dict(color="pink",width=.5))
    # cumulative ticks and timings
    intervals_acc = np.add.accumulate(intervals, dtype=np.float32)
    stepper_timings = intervals_acc / TIMER_TICKS_PER_FRAME

    traces = []

    # =======================================================
    # 1) POSITIONS (row 1)
    # =======================================================
    pos_x = np.arange(0, len(target_pos) + 1)      # frames
    pos_y_target = [0, *target_pos]
    
    pos_y_done = np.concatenate([[0], np.cumsum(dirs)])

    traces.append(
        go.Scattergl(
            x=pos_x,
            y=pos_y_target,
            mode="lines",
            line=dict(width=1, color="deepskyblue"),
            name="target pos",
            xaxis="x",
            yaxis="y",
        )
    )
    traces.append(
        go.Scattergl(
            x=[0, *stepper_timings],
            y=pos_y_done,
            mode="markers+lines",
            marker=done_marker,
            line=dict(width=2, color="darkred"),
            line_shape="hv",
            name="actual pos",
            xaxis="x",
            yaxis="y",
        )
    )

    # =======================================================
    # 2) VELOCITIES (row 2)
    # =======================================================
    vel_x_target = np.arange(0, len(target_pos))  # frame indices
    vel_y_target = np.diff(target_pos, prepend=0) * stepsPerMs_to_mmPerS

    vel_x_done = stepper_timings
    vel_y_done = get_step_velocities(stepper_timings) * stepsPerMs_to_mmPerS * dirs

    traces.append(
        go.Scattergl(
            x=vel_x_target,
            y=vel_y_target,
            mode="lines",
            line=dict(width=1, color="deepskyblue"),
            line_shape="hv",
            name="target vel",
            xaxis="x2",
            yaxis="y2",
        )
    )
    traces.append(
        go.Scattergl(
            x=vel_x_done,
            y=vel_y_done,
            mode="markers+lines",
            marker=done_marker,
            line=dict(width=2, color="darkred"),
            line_shape="vh",
            name="actual vel",
            xaxis="x2",
            yaxis="y2",
        )
    )

    # =======================================================
    # 3) TICKS PER STEP (row 3)
    # =======================================================
    # Δpos over whole sequence
    delta_pos_full = np.diff(target_pos, prepend=0)
    mask = delta_pos_full != 0

    target_pos_masked = target_pos[mask]
    vel_x_target_masked = vel_x_target[mask]

    delta_pos = np.diff(target_pos_masked, prepend=0)
    delta_frames = np.diff(vel_x_target_masked, prepend=0)

    y_ticks_per_step = delta_frames * TIMER_TICKS_PER_FRAME / delta_pos
    # drop bogus first
    y_ticks_per_step = abs(y_ticks_per_step[1:])
    x_ticks_per_step = vel_x_target_masked[1:]

    done_intervals_x = stepper_timings
    done_intervals_y = np.abs(intervals)

    traces.append(
        go.Scattergl(
            x=x_ticks_per_step,
            y=y_ticks_per_step,
            mode="lines",
            line=dict(width=1, color="deepskyblue"),
            line_shape="vh",
            name="target intervals",
            xaxis="x3",
            yaxis="y3",
        )
    )
    traces.append(
        go.Scattergl(
            x=done_intervals_x,
            y=done_intervals_y,
            mode="markers+lines",
            marker=done_marker,
            line=dict(width=2, color="darkred"),
            line_shape="vh",
            name="done intervals",
            xaxis="x3",
            yaxis="y3",
        )
    )

    # =======================================================
    # 4) STEPS (row 4)
    # =======================================================

    traces.append(
        go.Scattergl(
            x=stepper_timings,
            y=np.zeros(len(stepper_timings)),
            mode="markers",
            marker=dict(
                symbol="line-ns",  # vertical line marker
                size=100,          # length in *pixels*
                color="red",
            ),
            name="steps",
            xaxis="x4",
            yaxis="y4",
        )
    )

    # =======================================================
    # FIGURE
    # =======================================================
    fig = go.Figure(
        data=traces,
        layout=dict(
            grid=dict(rows=4, columns=1, pattern="independent"),
            xaxis=dict(showticklabels=True),
            xaxis2=dict(matches="x", showticklabels=True),
            xaxis3=dict(matches="x", showticklabels=True),
            xaxis4=dict(
                title="Frame (ms)",
                # dtick=1,
                range=[0, len(target_pos)],
                matches="x",
            ),
            yaxis=dict(
                title="steps",
                # range=[0, None],
            ),
            yaxis2=dict(title="mm / s"),
            yaxis3=dict(title="ticks / step"),
            yaxis4=dict(showticklabels=False, showgrid=False),
            height=1800,
            showlegend=True,
        ),
    )

    fig.show(config={"displaylogo": False, "responsive": True})
