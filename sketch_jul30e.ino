const uint8_t selectionPin = A4;
const uint8_t trigPin = 10;
const uint8_t echoPin = 11;

const uint8_t buttonPins[4] = {8, 7, 6, 5};
const uint8_t ledPins[4] = {A0, A1, A2, A3};

enum GameMode
{
    MODE_DISTANCE,
    MODE_MEMORY
};

GameMode chosenMode = MODE_DISTANCE;

uint8_t readButtonsMask()
{
    uint8_t mask = 0;

    for (uint8_t i = 0; i < 4; i++)
    {
        if (digitalRead(buttonPins[i]) == LOW)
            mask |= (1 << i);
    }

    return mask;
}

void waitUntilButtonsReleased()
{
    while (readButtonsMask() != 0)
        delay(10);
}

int waitForButton()
{
    while (true)
    {
        for (int i = 0; i < 4; i++)
        {
            if (digitalRead(buttonPins[i]) == LOW)
            {
                delay(30);

                if (digitalRead(buttonPins[i]) == LOW)
                {
                    while (digitalRead(buttonPins[i]) == LOW)
                        delay(5);

                    delay(30);
                    return i;
                }
            }
        }

        delay(5);
    }
}

void sendLine(const char *text)
{
    Serial.println(text);
    Serial.flush();
    delay(10);
}

void sendLineFmt(const char *prefix, int value, const char *suffix)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "%s%d%s", prefix, value, suffix);
    sendLine(buf);
}

void clearDisplay()
{
    Serial.println();
    Serial.flush();
    Serial.println("CLEAR");
    Serial.flush();
    delay(120);
}

void showSelectionScreen(GameMode mode)
{
    clearDisplay();
    sendLine("Select Game");

    if (mode == MODE_DISTANCE)
        sendLine("Distance Guesser");
    else
        sendLine("Memory Game");

    sendLine("Press any button");
}

void flashLed(uint8_t index, unsigned int ms)
{
    if (index > 3)
        return;

    digitalWrite(ledPins[index], HIGH);
    delay(ms);
    digitalWrite(ledPins[index], LOW);
}

uint16_t readDistanceOnce()
{
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin, LOW);

    unsigned long duration = pulseIn(echoPin, HIGH, 30000UL);

    if (duration == 0)
        return 0xFFFF;

    float cm = duration * 0.0343f / 2.0f;

    if (cm < 0.0f)
        return 0xFFFF;

    if (cm > 65534.0f)
        cm = 65534.0f;

    return (uint16_t)(cm + 0.5f);
}

uint16_t readDistanceAverage(uint8_t samples)
{
    uint32_t sum = 0;
    uint8_t count = 0;

    for (uint8_t i = 0; i < samples; i++)
    {
        uint16_t d = readDistanceOnce();

        if (d != 0xFFFF)
        {
            sum += d;
            count++;
        }

        delay(20);
    }

    if (count == 0)
        return 0xFFFF;

    return (uint16_t)(sum / count);
}

void haltForever()
{
    while (true)
        delay(1000);
}

void runDistanceGuesser()
{
    uint16_t target = (uint16_t)random(3, 21);

    clearDisplay();
    sendLine("Distance Guesser");
    sendLineFmt("Target: ", target, " cm");
    sendLine("Move object");
    sendLine("Press button when ready");

    waitUntilButtonsReleased();

    while (readButtonsMask() == 0)
        delay(10);

    waitUntilButtonsReleased();

    uint16_t measured = readDistanceAverage(5);

    clearDisplay();
    sendLine("Distance Guesser");
    sendLineFmt("Target: ", target, " cm");

    if (measured == 0xFFFF)
    {
        sendLine("Yours: no reading");
        sendLine("Error: n/a");
        sendLine("Score: 0");
        sendLine("Reset Nano");
        haltForever();
    }

    sendLineFmt("Yours: ", measured, " cm");

    int error = abs((int)target - (int)measured);
    int score = 100 - error * 8;

    if (score < 0)
        score = 0;

    sendLineFmt("Error: ", error, " cm");
    sendLineFmt("Score: ", score, "");

    sendLine("Reset Nano");
    haltForever();
}

void playSequence(const uint8_t *sequence, uint8_t len)
{
    clearDisplay();
    sendLine("Memory Game");
    sendLine("Watch sequence");
    sendLine("");

    for (uint8_t i = 0; i < len; i++)
    {
        flashLed(sequence[i], 350);
        delay(180);
    }
}

void runMemoryGame()
{
    const uint8_t maxLen = 64;
    uint8_t sequence[maxLen];
    uint8_t seqLen = 3;
    uint8_t roundsCompleted = 0;

    for (uint8_t i = 0; i < seqLen; i++)
        sequence[i] = (uint8_t)random(0, 4);

    clearDisplay();
    sendLine("Memory Game");
    sendLine("Watch sequence");
    sendLine("Reset = restart");
    delay(1500);

    while (true)
    {
        if (seqLen >= maxLen)
            seqLen = maxLen - 1;

        playSequence(sequence, seqLen);

        clearDisplay();
        sendLine("Memory Game");
        sendLine("Your turn");
        sendLine("");

        for (uint8_t i = 0; i < seqLen; i++)
        {
            int pressedIndex = waitForButton();

            if (pressedIndex != (int)sequence[i])
            {
                clearDisplay();
                sendLine("Wrong");
                sendLineFmt("Level: ", roundsCompleted, "");
                sendLineFmt("Score: ", roundsCompleted, "");
                sendLine("Reset Nano");
                haltForever();
            }

            flashLed((uint8_t)pressedIndex, 120);
        }

        roundsCompleted++;

        if (seqLen < maxLen)
            sequence[seqLen++] = (uint8_t)random(0, 4);

        clearDisplay();
        sendLine("Correct");
        sendLineFmt("Level: ", roundsCompleted, "");
        sendLine("Next round");
        delay(700);
    }
}

void setup()
{
    Serial.begin(115200);

    pinMode(selectionPin, INPUT_PULLUP);
    pinMode(trigPin, OUTPUT);
    pinMode(echoPin, INPUT);

    for (uint8_t i = 0; i < 4; i++)
    {
        pinMode(buttonPins[i], INPUT_PULLUP);
        pinMode(ledPins[i], OUTPUT);
        digitalWrite(ledPins[i], LOW);
    }

    pinMode(9, OUTPUT);
    pinMode(12, OUTPUT);
    digitalWrite(9, HIGH);
    digitalWrite(12, LOW);

    digitalWrite(trigPin, LOW);

    randomSeed(analogRead(A5));

    delay(500);

    GameMode lastShownMode = digitalRead(selectionPin) == LOW ? MODE_DISTANCE : MODE_MEMORY;
    showSelectionScreen(lastShownMode);

    while (true)
    {
        GameMode currentMode = digitalRead(selectionPin) == LOW ? MODE_DISTANCE : MODE_MEMORY;

        if (currentMode != lastShownMode)
        {
            lastShownMode = currentMode;
            showSelectionScreen(lastShownMode);
        }

        if (readButtonsMask() != 0)
        {
            waitUntilButtonsReleased();
            chosenMode = currentMode;
            break;
        }

        delay(20);
    }

    clearDisplay();

    if (chosenMode == MODE_DISTANCE)
    {
        sendLine("Starting");
        sendLine("Distance Guesser");
    }
    else
    {
        sendLine("Starting");
        sendLine("Memory Game");
    }

    delay(800);

    if (chosenMode == MODE_DISTANCE)
        runDistanceGuesser();
    else
        runMemoryGame();
}

void loop()
{
}