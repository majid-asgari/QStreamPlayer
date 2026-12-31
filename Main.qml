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

        Text {
            anchors.centerIn: parent
            width: parent.width - 80
            color: "white"
            font.pixelSize: 24
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: streamStatus.message
            visible: text.length > 0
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