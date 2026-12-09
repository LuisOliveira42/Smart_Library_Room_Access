#include "nfc/NFCListener.h"

static const long PERIOD_NS = 100000000;       // 100 ms in nanoseconds
static const time_t DEBOUNCE_SECONDS = 2;

NFCListener::NFCListener(CardQueue& queue, const std::string& device)
    : reader(device), queue(queue), lastReadTime(0)
{
}

bool NFCListener::isReady() const
{
    return reader.isReady();
}

void NFCListener::run()
{
    struct timespec next;
    std::string cardID;

    clock_gettime(CLOCK_MONOTONIC, &next);     // next = current time

    while (true) {
        if (reader.readCard(cardID)) {
            time_t now = time(nullptr);
            if (!isRepeated(cardID, now)) {
                queue.push(cardID);
                lastID = cardID;
                lastReadTime = now;
            }
        }

        /* next += 100 ms, then sleep until that instant (absolute time,
         * so the period does not drift with the time spent reading) */
        next.tv_nsec += PERIOD_NS;
        if (next.tv_nsec >= 1000000000) {
            next.tv_nsec -= 1000000000;
            next.tv_sec++;
        }
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, nullptr);
    }
}

bool NFCListener::isRepeated(const std::string& cardID, time_t now) const
{
    return cardID == lastID && (now - lastReadTime) < DEBOUNCE_SECONDS;
}
