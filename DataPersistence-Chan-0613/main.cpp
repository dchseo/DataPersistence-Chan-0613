// DataPersistence-Chan-0613 — Repository CRUD 콘솔 데모.
//
// ConsoleMVC-Chan-0613에서 확정한 ISampleRepository/IOrderRepository를
// JsonSampleRepository/JsonOrderRepository(JSON 파일 기반 구현체)로 구동하여,
// 프로그램을 다시 실행해도 data/samples.json, data/orders.json에 저장된
// 내용이 그대로 남아 있는지(데이터 영속성) 확인할 수 있는 콘솔 메뉴를 제공한다.

#include "Model/Sample.h"
#include "Model/Order.h"
#include "Model/Repository/JsonSampleRepository.h"
#include "Model/Repository/JsonOrderRepository.h"

#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#ifdef _WIN32
#include <Windows.h>
#endif

using namespace Model;

namespace
{
    constexpr const char* kSamplesFilePath = "data/samples.json";
    constexpr const char* kOrdersFilePath = "data/orders.json";

    // 표준 입력이 끝난 상태(EOF)에서 더 이상 읽을 수 없을 때 던져진다.
    struct EndOfInput {};

    std::string StripTrailingCR(std::string s)
    {
        while (!s.empty() && (s.back() == '\r' || s.back() == '\n'))
        {
            s.pop_back();
        }
        return s;
    }

    std::string ReadLine(const std::string& label)
    {
        std::cout << label;
        std::string line;
        if (!std::getline(std::cin, line))
        {
            throw EndOfInput{};
        }
        return StripTrailingCR(line);
    }

    std::string ReadNonEmptyLine(const std::string& label)
    {
        while (true)
        {
            std::string line = ReadLine(label);
            if (!line.empty())
            {
                return line;
            }
            std::cout << "  (비어 있을 수 없습니다. 다시 입력해 주세요)\n";
        }
    }

    int ReadInt(const std::string& label)
    {
        while (true)
        {
            const std::string line = ReadLine(label);
            try
            {
                size_t consumed = 0;
                const int value = std::stoi(line, &consumed);
                if (consumed == line.size())
                {
                    return value;
                }
            }
            catch (...)
            {
                // 아래에서 재입력 안내
            }
            std::cout << "  (정수를 정확히 입력해 주세요)\n";
        }
    }

    double ReadDouble(const std::string& label)
    {
        while (true)
        {
            const std::string line = ReadLine(label);
            try
            {
                size_t consumed = 0;
                const double value = std::stod(line, &consumed);
                if (consumed == line.size())
                {
                    return value;
                }
            }
            catch (...)
            {
                // 아래에서 재입력 안내
            }
            std::cout << "  (숫자를 정확히 입력해 주세요)\n";
        }
    }

    void PrintSample(const Sample& sample)
    {
        std::cout << std::left
                   << std::setw(10) << sample.GetSampleId()
                   << std::setw(20) << sample.GetName()
                   << "평균생산시간=" << std::setw(6) << sample.GetAvgProductionTime()
                   << "수율=" << std::setw(6) << sample.GetYield()
                   << "재고=" << sample.GetStock() << "\n";
    }

    void PrintOrder(const Order& order)
    {
        std::cout << std::left
                   << std::setw(14) << order.GetOrderId()
                   << std::setw(10) << order.GetSampleId()
                   << std::setw(14) << order.GetCustomerName()
                   << "수량=" << std::setw(6) << order.GetQuantity()
                   << "상태=" << ToString(order.GetStatus()) << "\n";
    }

    void RunSampleMenu(JsonSampleRepository& repository)
    {
        bool back = false;
        while (!back)
        {
            std::cout << "\n[시료 관리] 1.등록 2.목록 3.이름검색 4.재고수정 5.삭제 0.뒤로\n";
            switch (ReadInt("선택 > "))
            {
            case 1:
            {
                const auto sampleId = ReadNonEmptyLine("시료 ID > ");
                if (repository.FindById(sampleId).has_value())
                {
                    std::cout << "  이미 존재하는 시료 ID 입니다.\n";
                    break;
                }
                const auto name = ReadNonEmptyLine("이름 > ");
                const auto avgProductionTime = ReadDouble("평균 생산시간 > ");
                const auto yieldRate = ReadDouble("수율(0~1) > ");
                const auto initialStock = ReadInt("초기 재고 > ");
                repository.Add(Sample(sampleId, name, avgProductionTime, yieldRate, initialStock));
                std::cout << "  등록 완료. (data/samples.json 저장됨)\n";
                break;
            }
            case 2:
            {
                const auto samples = repository.GetAll();
                std::cout << "  총 " << samples.size() << "건\n";
                for (const auto& sample : samples)
                {
                    PrintSample(sample);
                }
                break;
            }
            case 3:
            {
                const auto keyword = ReadNonEmptyLine("검색어 > ");
                const auto samples = repository.FindByNameContains(keyword);
                std::cout << "  " << samples.size() << "건 검색됨\n";
                for (const auto& sample : samples)
                {
                    PrintSample(sample);
                }
                break;
            }
            case 4:
            {
                const auto sampleId = ReadNonEmptyLine("수정할 시료 ID > ");
                const auto existing = repository.FindById(sampleId);
                if (!existing.has_value())
                {
                    std::cout << "  존재하지 않는 시료 ID 입니다.\n";
                    break;
                }
                const auto newStock = ReadInt("새 재고 수량 > ");
                Sample updated(sampleId, existing->GetName(), existing->GetAvgProductionTime(),
                                existing->GetYield(), newStock);
                repository.Update(updated);
                std::cout << "  수정 완료. (data/samples.json 저장됨)\n";
                break;
            }
            case 5:
            {
                const auto sampleId = ReadNonEmptyLine("삭제할 시료 ID > ");
                if (repository.Remove(sampleId))
                {
                    std::cout << "  삭제 완료. (data/samples.json 저장됨)\n";
                }
                else
                {
                    std::cout << "  존재하지 않는 시료 ID 입니다.\n";
                }
                break;
            }
            case 0:
                back = true;
                break;
            default:
                std::cout << "  잘못된 선택입니다.\n";
                break;
            }
        }
    }

    void RunOrderMenu(JsonOrderRepository& repository)
    {
        bool back = false;
        while (!back)
        {
            std::cout << "\n[주문 관리] 1.접수 2.전체목록 3.상태별조회 4.상태변경 5.삭제 0.뒤로\n";
            switch (ReadInt("선택 > "))
            {
            case 1:
            {
                const auto orderId = ReadNonEmptyLine("주문 ID > ");
                if (repository.FindById(orderId).has_value())
                {
                    std::cout << "  이미 존재하는 주문 ID 입니다.\n";
                    break;
                }
                const auto sampleId = ReadNonEmptyLine("시료 ID > ");
                const auto customerName = ReadNonEmptyLine("고객명 > ");
                const auto quantity = ReadInt("주문 수량 > ");
                repository.Add(Order(orderId, sampleId, customerName, quantity));
                std::cout << "  접수 완료. (data/orders.json 저장됨)\n";
                break;
            }
            case 2:
            {
                const auto orders = repository.GetAll();
                std::cout << "  총 " << orders.size() << "건\n";
                for (const auto& order : orders)
                {
                    PrintOrder(order);
                }
                break;
            }
            case 3:
            {
                std::cout << "  RESERVED / PRODUCING / CONFIRMED / RELEASED / REJECTED 중 입력\n";
                const auto statusText = ReadNonEmptyLine("상태 > ");
                try
                {
                    const auto orders = repository.FindByStatus(OrderStatusFromString(statusText));
                    std::cout << "  " << orders.size() << "건\n";
                    for (const auto& order : orders)
                    {
                        PrintOrder(order);
                    }
                }
                catch (const std::invalid_argument&)
                {
                    std::cout << "  알 수 없는 상태값입니다.\n";
                }
                break;
            }
            case 4:
            {
                const auto orderId = ReadNonEmptyLine("상태를 변경할 주문 ID > ");
                const auto existing = repository.FindById(orderId);
                if (!existing.has_value())
                {
                    std::cout << "  존재하지 않는 주문 ID 입니다.\n";
                    break;
                }
                std::cout << "  RESERVED / PRODUCING / CONFIRMED / RELEASED / REJECTED 중 입력\n";
                const auto statusText = ReadNonEmptyLine("새 상태 > ");
                try
                {
                    Order updated = *existing;
                    updated.SetStatus(OrderStatusFromString(statusText));
                    repository.Update(updated);
                    std::cout << "  수정 완료. (data/orders.json 저장됨)\n";
                }
                catch (const std::invalid_argument&)
                {
                    std::cout << "  알 수 없는 상태값입니다.\n";
                }
                break;
            }
            case 5:
            {
                const auto orderId = ReadNonEmptyLine("삭제할 주문 ID > ");
                if (repository.Remove(orderId))
                {
                    std::cout << "  삭제 완료. (data/orders.json 저장됨)\n";
                }
                else
                {
                    std::cout << "  존재하지 않는 주문 ID 입니다.\n";
                }
                break;
            }
            case 0:
                back = true;
                break;
            default:
                std::cout << "  잘못된 선택입니다.\n";
                break;
            }
        }
    }
}

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    JsonSampleRepository sampleRepository(kSamplesFilePath);
    JsonOrderRepository orderRepository(kOrdersFilePath);

    std::cout << "DataPersistence-Chan-0613 — JSON Repository CRUD 데모\n";
    std::cout << "(재실행해도 " << kSamplesFilePath << ", " << kOrdersFilePath << " 내용이 유지되는지 확인하세요)\n";

    try
    {
        bool running = true;
        while (running)
        {
            std::cout << "\n[메인 메뉴] 1.시료 관리 2.주문 관리 0.종료\n";
            switch (ReadInt("선택 > "))
            {
            case 1:
                RunSampleMenu(sampleRepository);
                break;
            case 2:
                RunOrderMenu(orderRepository);
                break;
            case 0:
                running = false;
                break;
            default:
                std::cout << "  잘못된 선택입니다.\n";
                break;
            }
        }
    }
    catch (const EndOfInput&)
    {
        std::cout << "\n입력이 종료되어 프로그램을 종료합니다.\n";
    }

    return 0;
}
