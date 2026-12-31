import QtQuick
import QtQuick.Controls

ApplicationWindow {
    visible: true
    width: 900
    height: 600

    title: "FFmpeg Video Player"

    Rectangle {
        anchors.fill: parent
        color: "black"

        Image {
            id: videoImage
            anchors.fill: parent
            fillMode: Image.PreserveAspectFit
            cache: false
            source: "image://video/frame"
        }

        Timer {
            interval: 33
            running: true
            repeat: true

            onTriggered: {
                videoImage.source =
                    "image://video/frame?frame=" + Date.now()
            }
        }
    }
}