import QtQuick
import QtQuick.Shapes
import IslandBackend

Item {
    id: root

    property real iconScale: 1.0
    property real slashProgress: 1.0
    property color strokeColor: StyleTokens.accent
    property color slashColor: strokeColor
    property real bellStrokeWidth: 2.0
    property real slashStrokeWidth: 2.1

    implicitWidth: 24 * iconScale
    implicitHeight: 24 * iconScale
    width: implicitWidth
    height: implicitHeight

    Shape {
        width: 24
        height: 24
        scale: root.iconScale
        transformOrigin: Item.TopLeft
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            fillColor: StyleTokens.transparent
            strokeColor: root.strokeColor
            strokeWidth: root.bellStrokeWidth
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            PathSvg {
                path: "M22 17H2a3 3 0 0 0 3-3V9a7 7 0 0 1 14 0v5a3 3 0 0 0 3 3zm-8.27 4a2 2 0 0 1-3.46 0"
            }
        }

        ShapePath {
            fillColor: StyleTokens.transparent
            strokeColor: root.slashProgress > 0.01 ? root.slashColor : StyleTokens.transparent
            strokeWidth: root.slashStrokeWidth
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            PathMove {
                x: 1
                y: 1
            }

            PathLine {
                x: 1 + 22 * Math.max(0, Math.min(1, root.slashProgress))
                y: 1 + 22 * Math.max(0, Math.min(1, root.slashProgress))
            }
        }
    }
}
