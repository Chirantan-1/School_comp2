#include <MCUFRIEND_kbv.h>

#define BLACK 0x0000
#define WHITE 0xFFFF

MCUFRIEND_kbv tft;

String line = "";

int cursorX = 5;
int cursorY = 5;

void newLine()
{
    cursorX = 5;
    cursorY += 20;

    if (cursorY > 300)
    {
        tft.fillScreen(BLACK);
        cursorY = 5;
    }
}

void printText(String text)
{
    tft.setTextColor(WHITE);
    tft.setTextSize(2);

    tft.setCursor(cursorX, cursorY);
    tft.print(text);

    newLine();
}

void setup()
{
    Serial.begin(115200);

    uint16_t ID = tft.readID();

    if (ID == 0xD3D3)
        ID = 0x9486;

    tft.begin(ID);
    tft.setRotation(1);
    tft.fillScreen(BLACK);

    printText("Serial Display Ready");
}

void loop()
{
    while (Serial.available())
    {
        char c = Serial.read();

        if (c == '\n')
        {
            line.trim();
            
            if(line == "CLEAR")
            {
                tft.fillScreen(BLACK);
                cursorX = 5;
                cursorY = 5;
            }
            else
            {
                printText(line);
            }

            line = "";
        }
        else
        {
            line += c;

            if (line.length() > 35)
            {
                printText(line);
                line = "";
            }
        }
    }
}