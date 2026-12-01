#include "commandparser.h"

ParsedCommand CommandParser::parse(const QString& input)
{
    ParsedCommand result;
    const QString trimmed = input.trimmed();
    if (trimmed.isEmpty())
        return result;

    const QStringList tokens = trimmed.split(' ', Qt::SkipEmptyParts);
    const QString command = tokens.first().toLower();

    if (command == "reset") {
        if (tokens.size() > 1)
            result.errorMessage = "Команда reset не принимает аргументов.";
        return result;
    }

    if (command == "filter") {
        if (tokens.size() != 2) {
            result.errorMessage = "Формат: filter <tcp|udp>";
            return result;
        }
        const QString proto = tokens.at(1).toLower();
        if (proto != "tcp" && proto != "udp") {
            result.errorMessage = "Протокол должен быть tcp или udp.";
            return result;
        }
        result.isValid = true;
        result.command = "filter";
        result.argument = proto;
        return result;
    }

    if (command == "find") {
        if (tokens.size() != 2) {
            result.errorMessage = "Формат: find <порт>";
            return result;
        }
        bool ok = false;
        const int port = tokens.at(1).toInt(&ok);
        if (!ok) {
            result.errorMessage = "Порт должен быть числом.";
            return result;
        }
        if (port < 1 || port > 65535) {
            result.errorMessage = "Порт должен быть в диапазоне 1–65535.";
            return result;
        }
        result.isValid = true;
        result.command = "find";
        result.argument = QString::number(port);
        return result;
    }

    result.errorMessage = "Неизвестная команда. Доступно: filter, find, reset.";
    return result;
}