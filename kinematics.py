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

    def rotate_to(self, base: Vector2D, current: Vector2D, target: Vector2D, max_step_deg=20.0) -> float:
        curVector = np.array([current.x - base.x, current.y - base.y, 0.0], dtype=float)
        targetVector = np.array([target.x - base.x, target.y - base.y, 0.0], dtype=float)

        # Normalize vectors
        norm_cur = np.linalg.norm(curVector)
        norm_target = np.linalg.norm(targetVector)
        
        if norm_cur < 1e-6 or norm_target < 1e-6:
            return 0.0
        curVector /= norm_cur
        targetVector /= norm_target

        # Dot product cosine of angle
        cosAngle = np.clip(np.dot(targetVector, curVector), -1.0, 1.0)

        # Vectors already aligned
        if cosAngle > 0.99999:
            return 0.0

        # Cross Product determine direction
        cross = np.cross(curVector, targetVector)
        angle = np.degrees(np.arccos(cosAngle))

        # Determine direction of rotation
        if cross[2] > 0.0:
            delta_angle = -angle  # clockwise
            print("Clockwise rotation by {:.2f} degrees".format(angle))
        else:
            delta_angle = angle   # counter-clockwise
            print("Counter-Clockwise rotation by {:.2f} degrees".format(angle))

        # APPLY MAX STEP / DAMPING
        delta_angle = np.clip(delta_angle, -max_step_deg, max_step_deg)

        return delta_angle



    def inverse_kinematics(self, target: Vector2D, maximum_loopcount = 20, tolerance = 3.0, visualise = False) -> list[Vector2D]:
        if len(self.positions) == 0:
            self.positions = self.forward_kinematics()
        
        self.vis.draw(self.positions, title="Initial position", target=target)

        for i in range(maximum_loopcount):
            end_effector = self.positions[-1]

            # Check if End Effector is close enough to target
            if np.hypot(end_effector.x - target.x, end_effector.y - target.y) < tolerance:
                print("Target reached within tolerance.")
                return self.positions
            
            # Loop backwards through joints
            for j in reversed(range(len(self.angles))):
                base = self.positions[j]
                current = self.positions[-1]  # end effector
                delta_angle = self.rotate_to(base, current, target)
                self.angles[j] += delta_angle
                self.positions = self.forward_kinematics()
                self.vis.draw(self.positions, title="IK Adjustment Step " + str(i + 1) + ", Joint " + str(j + 1), target=target)

        return self.positions
    

links = [50.0, 40.0, 35.0]        # in units
angles = [0.0, 20.0, 45.0]        # in degrees
target = Vector3D(10.0, 90.0, 0.0)   # target position for IK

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