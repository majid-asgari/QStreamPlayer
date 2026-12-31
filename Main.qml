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

        Rectangle {
            anchors.centerIn: parent
            width: Math.min(parent.width - 40,
                            statusText.implicitWidth + 40)
            height: statusText.implicitHeight + 24
            radius: 8
            color: "#CC202020"
            border.color: "#CCFFFFFF"
            border.width: 1
            visible: streamStatus.message.length > 0

            Text {
                id: statusText
                anchors.centerIn: parent
                width: parent.width - 40
                color: "white"
                font.pixelSize: 22
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                wrapMode: Text.Wrap
                text: streamStatus.message
            }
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