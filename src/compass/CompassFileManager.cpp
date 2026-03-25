#include "CompassFileManager.h"
#include <QFileInfo>
#include <QFile>

namespace Compass {

FileManager::FileManager(ApiClient *apiClient, QObject *parent)
    : QObject(parent)
    , m_api(apiClient)
    , m_downloadNam(new QNetworkAccessManager(this))
{
    connect(m_api, &ApiClient::fileUploadInfoReceived,
            this, &FileManager::onUploadInfoReceived);
    connect(m_api, &ApiClient::fileUploaded,
            this, &FileManager::onFileUploaded);
}

int FileManager::guessFileSource(const QString &filePath) const
{
    QFileInfo fi(filePath);
    QString ext = fi.suffix().toLower();

    if (ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "gif" || ext == "bmp" || ext == "webp") {
        return 3; // картинка
    } else if (ext == "mp4" || ext == "avi" || ext == "mkv" || ext == "mov" || ext == "wmv") {
        return 4; // видео
    } else if (ext == "mp3" || ext == "wav" || ext == "ogg" || ext == "flac" || ext == "aac") {
        return 5; // аудио
    } else if (ext == "pdf" || ext == "doc" || ext == "docx" || ext == "xls" || ext == "xlsx"
               || ext == "ppt" || ext == "pptx" || ext == "txt" || ext == "csv") {
        return 6; // документ
    } else if (ext == "zip" || ext == "rar" || ext == "7z" || ext == "tar" || ext == "gz") {
        return 7; // архив
    }

    return 2; // файл (общий)
}

void FileManager::uploadFileToChat(int companyId, const QString &filePath, int fileSource)
{
    QFileInfo fi(filePath);
    if (!fi.exists()) {
        emit uploadError(QStringLiteral("File not found: %1").arg(filePath));
        return;
    }

    m_pendingFilePath = filePath;
    m_pendingFileName = fi.fileName();
    m_pendingCompanyId = companyId;
    m_isDataUpload = false;
    m_pendingData.clear();

    int source = (fileSource > 0) ? fileSource : guessFileSource(filePath);
    m_api->getFileUploadInfo(companyId, source);
}

void FileManager::uploadDataToChat(int companyId, const QByteArray &data,
                                    const QString &fileName, const QString &mimeType,
                                    int fileSource)
{
    m_pendingData = data;
    m_pendingFileName = fileName;
    m_pendingMimeType = mimeType;
    m_pendingCompanyId = companyId;
    m_isDataUpload = true;
    m_pendingFilePath.clear();

    m_api->getFileUploadInfo(companyId, fileSource);
}

void FileManager::onUploadInfoReceived(bool success, const FileUploadInfo &info)
{
    if (!success) {
        emit uploadError("Failed to get upload info from server");
        return;
    }

    if (m_isDataUpload) {
        if (m_pendingData.isEmpty()) {
            emit uploadError("No data to upload");
            return;
        }
        m_api->uploadFileData(info.nodeUrl, info.uploadToken,
                              m_pendingData, m_pendingFileName, m_pendingMimeType);
    } else {
        if (m_pendingFilePath.isEmpty()) {
            emit uploadError("No file to upload");
            return;
        }
        m_api->uploadFile(info.nodeUrl, info.uploadToken,
                          m_pendingFilePath, m_pendingFileName);
    }
}

void FileManager::onFileUploaded(bool success, const UploadedFile &file)
{
    m_pendingFilePath.clear();
    m_pendingFileName.clear();
    m_pendingData.clear();
    m_isDataUpload = false;

    if (!success) {
        emit uploadError("Failed to upload file");
        return;
    }

    emit fileReadyToSend(file);
}

void FileManager::downloadFile(const QString &fileUrl, const QString &savePath)
{
    QNetworkRequest request = QNetworkRequest(QUrl(fileUrl));
    QNetworkReply *reply = m_downloadNam->get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply, savePath]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit downloadError(reply->errorString());
            return;
        }

        QFile file(savePath);
        if (!file.open(QIODevice::WriteOnly)) {
            emit downloadError(QStringLiteral("Cannot write to: %1").arg(savePath));
            return;
        }

        file.write(reply->readAll());
        file.close();

        emit downloadFinished(savePath);
    });
}

} // namespace Compass
