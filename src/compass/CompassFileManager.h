#ifndef COMPASSFILEMANAGER_H
#define COMPASSFILEMANAGER_H

#include <QObject>
#include <QNetworkAccessManager>
#include "CompassApiClient.h"
#include "CompassTypes.h"

namespace Compass {

/// Менеджер файлов: загрузка файлов на сервер и скачивание.
/// Использует двухшаговый процесс: получение URL ноды -> загрузка на ноду.
class FileManager : public QObject
{
    Q_OBJECT
public:
    explicit FileManager(ApiClient *apiClient, QObject *parent = nullptr);

    /// Загрузить файл в чат.
    /// fileSource: 2=файл, 3=картинка, 4=видео, 5=аудио, 6=документ, 7=архив, 8=голосовое
    void uploadFileToChat(int companyId, const QString &filePath, int fileSource = 0);

    /// Загрузить данные из буфера обмена (raw bytes) в чат
    void uploadDataToChat(int companyId, const QByteArray &data,
                          const QString &fileName, const QString &mimeType,
                          int fileSource = 3);

    /// Скачать файл по URL
    void downloadFile(const QString &fileUrl, const QString &savePath);

signals:
    void fileReadyToSend(const UploadedFile &file);
    void uploadProgress(int percent);
    void uploadError(const QString &error);
    void downloadFinished(const QString &savePath);
    void downloadError(const QString &error);

private slots:
    void onUploadInfoReceived(bool success, const FileUploadInfo &info);
    void onFileUploaded(bool success, const UploadedFile &file);

private:
    int guessFileSource(const QString &filePath) const;

    ApiClient *m_api;
    QNetworkAccessManager *m_downloadNam;
    QString m_pendingFilePath;
    QString m_pendingFileName;
    QByteArray m_pendingData;
    QString m_pendingMimeType;
    bool m_isDataUpload = false;
    int m_pendingCompanyId = 0;
};

} // namespace Compass

#endif // COMPASSFILEMANAGER_H
