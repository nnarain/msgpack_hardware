from pathlib import Path

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    examples = Path(get_package_share_directory('msgpack_hardware')) / 'examples'
    robot_description = (examples / 'led.urdf').read_text()
    return LaunchDescription([
        Node(
            package='robot_state_publisher', executable='robot_state_publisher',
            parameters=[{'robot_description': robot_description}],
        ),
        Node(
            package='controller_manager', executable='ros2_control_node',
            parameters=[str(examples / 'controllers.yaml')], output='screen',
        ),
        Node(
            package='controller_manager', executable='spawner',
            arguments=['led_controller', '--controller-manager', '/controller_manager'],
            output='screen',
        ),
    ])
