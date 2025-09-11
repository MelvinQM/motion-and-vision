from dataclasses import dataclass
import numpy as np 
import matplotlib.pyplot as plt 

@dataclass
class Vector2D:
    x: float = 0.0
    y: float = 0.0

@dataclass
class Vector3D:
    x: float = 0.0
    y: float = 0.0
    z: float = 0.0

class RobotArmVisualizer:
    def __init__(self, links):
        self.links = links

    def draw(self, positions, title="Robot Arm", target: Vector2D = None):
        total_length = sum(self.links)

        fig, ax = plt.subplots()
        fig.suptitle(title, fontsize=12)

        # Set limits so base is at bottom and arm fits nicely
        ax.set_xlim(-total_length, total_length)
        ax.set_ylim(0, total_length * 1.2)

        ax.set_aspect("equal", adjustable="box")
        ax.grid(True, linestyle="--", alpha=0.6)

        for i in range(len(positions)-1):
            start, end = positions[i], positions[i+1]
            ax.plot([start.x, end.x], [start.y, end.y], "bo-", linewidth=3)

        # Mark end-effector
        ax.plot(positions[-1].x, positions[-1].y, "ro", markersize=8)

        # Mark target if provided
        if target is not None:
            ax.plot(target.x, target.y, "rx", markersize=10, markeredgewidth=2)

        plt.show()

class RobotArm:
    def __init__(self, links, angles):
        self.links: list[float] = links
        self.angles: list[float] = angles
        self.positions: list[Vector2D] = []
        self.vis = RobotArmVisualizer(links)

    def forward_kinematics(self, visualise = False, title="Forward Kinematics") -> list[Vector2D]:
        n_links = len(self.links)
        P: list[Vector2D] = [Vector2D(0,0)]  # Mounting point

        theta = 0.0
        x, y = 0.0, 0.0
        for i in range(n_links):
            theta += np.radians(self.angles[i])
            x += self.links[i] * np.sin(theta)
            y += self.links[i] * np.cos(theta)
            P.append(Vector2D(x, y))

        if visualise:
            self.vis.draw(P, title=title)
        return P

    def rotate_to(self, base: Vector2D, current: Vector2D, target: Vector2D) -> float:
        """
        Rotate current joint so that end effector moves closer to target.
        Returns the delta angle (in radians).
        """

        # Convert 2D positions to 3D vectors (z=0)
        v1 = Vector3D(current.x - base.x, current.y - base.y, 0.0)
        v2 = Vector3D(target.x - base.x, target.y - base.y, 0.0)

        # Convert to numpy arrays for vector operations
        v1_arr = np.array([v1.x, v1.y, v1.z], dtype=float)
        v2_arr = np.array([v2.x, v2.y, v2.z], dtype=float)

        # Normalize
        norm_v1 = np.linalg.norm(v1_arr)
        norm_v2 = np.linalg.norm(v2_arr)
        if norm_v1 < 1e-6 or norm_v2 < 1e-6:
            return 0.0

        v1_arr /= norm_v1
        v2_arr /= norm_v2

        # Dot product → angle magnitude
        dot = np.clip(np.dot(v1_arr, v2_arr), -1.0, 1.0)
        angle = np.arccos(dot)

        # Cross product → rotation direction
        cross = np.cross(v1_arr, v2_arr)
        if cross[2] < 0:
            angle = -angle

        # Return in degrees
        return np.degrees(angle)


    def inverse_kinematics(self, target: Vector2D, maximum_loopcount = 20, tolerance = 1.0, visualise = False) -> list[Vector2D]:
        if len(self.positions) == 0:
            self.positions = self.forward_kinematics(visualise, title="Initial Position")

        for i in range(maximum_loopcount):
            end_effector = self.positions[-1]

            # Check if   End Effector is close enough to target
            if np.hypot(end_effector.x - target.x, end_effector.y - target.y) < tolerance:
                return self.positions
            
            # Loop backwards through joints
            for j in reversed(range(len(self.angles))):
                base = self.positions[j]
                current = self.positions[-1]  # end effector
                delta_angle = self.rotate_to(base, current, target)
                max_step_deg = 20.0
                delta_angle = np.clip(delta_angle, -max_step_deg, max_step_deg)

                self.angles[j] += delta_angle
                self.positions = self.forward_kinematics(visualise, title="IK Adjustment Step " + str(i + 1) + ", Joint " + str(j + 1))
        return self.positions
    

links = [50, 40, 35]        # in units
angles = [0, 20, 45]        # in degrees
target = Vector2D(50, 80)   # target position for IK

def main():
    r = RobotArm(links, angles)

    # Forward Kinematics
    # positions = r.forward_kinematics(False)
    # print(positions)

    # Inverse Kinematics
    positions = r.inverse_kinematics(target, visualise=True)
    print(positions)

if __name__ == "__main__":
    main()