/**
 * @file main.c
 * @brief Steuerung einer 2-stelligen 7-Segment-Anzeige mit einem STM32F10x.
 * @details Das Programm implementiert das Multiplexing-Verfahren, um zwei 
 * Ziffern nacheinander an Port A auszugeben und über Port B zu schalten.
 */

#include <armv30_std.h>  /**< Standard-Bibliothek für spezifische Hardware-Funktionen */
#include <stm32f10x.h>   /**< CMSIS Standard-Header für STM32F10x-Serie */

/**
 * @brief Konfiguriert die benötigten GPIO-Ports.
 * @details Aktiviert die Clocks für GPIO Port A und B und setzt die Pins auf Output-Mode.
 */
void portConfig()
{
    /** Aktiviert den Takt für GPIO Port A im APB2-Bus-Register */
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;   
    
    /** Aktiviert den Takt für GPIO Port B im APB2-Bus-Register */
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;   
    
    /** Löscht alle Konfigurations-Bits für die ersten 8 Pins von Port A (PA0-PA7) */
    GPIOA->CRL &= 0x00000000;         
    
    /** Setzt PA0 bis PA7 auf "Output Mode 2MHz, Push-Pull" (Hex 2 entspricht 0010) */
    GPIOA->CRL |= 0x22222222;             
    
    /** Löscht alle Konfigurations-Bits für die Pins von Port B (PB0-PB7) */
    GPIOB->CRL &= 0x00000000;         
    
    /** Setzt PB0 und PB1 auf "Output Mode 2MHz, Push-Pull" */
    GPIOB->CRL |= 0x00000022;             
}

/**
 * @brief Schreibt das Bitmuster einer Zahl (0-9) auf Port A.
 * @param zahl Die anzuzeigende Ziffer (0 bis 9).
 */
void set7Seg(uint8_t zahl)
{
    /** @brief Lookup-Tabelle für 7-Segment-Codierung (Common Cathode) 
     * Bits: .gfedcba (Beispiel: 0x3F = 00111111 -> Segmente a-f leuchten) 
     */
    const uint8_t segmente[10] =
    {
        0b00111111, /**< Muster für 0 */
        0b00000110, /**< Muster für 1 */
        0b01011011, /**< Muster für 2 */
        0b01001111, /**< Muster für 3 */
        0b01100110, /**< Muster für 4 */
        0b01101101, /**< Muster für 5 */
        0b01111101, /**< Muster für 6 */
        0b00000111, /**< Muster für 7 */
        0b01111111, /**< Muster für 8 */
        0b01101111  /**< Muster für 9 */
    };

    /** Überprüft, ob die Zahl im darstellbaren Bereich liegt */
    if (zahl < 10)
    {
        /** Löscht die unteren 8 Bits am Port A, um alte Werte zu entfernen */
        GPIOA->ODR &= 0xFFFFFF00;       
        
        /** Setzt das Bitmuster der Zahl auf die Pins PA0 bis PA7 */
        GPIOA->ODR |= segmente[zahl];      
    }
}

/**
 * @brief Aktiviert die jeweilige Stelle der 7-Segment-Anzeige (Multiplexing).
 * @param zahl Die Nummer der Stelle (1 für Zehner, 2 für Einer).
 */
void segEnable(uint8_t zahl)
{
    /** Wenn Stelle 1 gewählt wird */
    if(zahl == 1)
    {
        /** Setzt alle Pins an Port B zurück */
        GPIOB->ODR &= 0b00000000;
        /** Aktiviert PB0 (Schaltet z.B. Transistor für Anzeige 1) */
        GPIOB->ODR |= 0b00000001;
    }
    /** Wenn Stelle 2 gewählt wird */
    else if(zahl == 2)
    {
        /** Setzt alle Pins an Port B zurück */
        GPIOB->ODR &= 0b00000000;
        /** Aktiviert PB1 (Schaltet z.B. Transistor für Anzeige 2) */
        GPIOB->ODR |= 0b00000010;
    }
}

/**
 * @brief Zerlegt eine Zahl in Zehner/Einer und gibt sie per Multiplexing aus.
 * @param zahl Der Wert, der angezeigt werden soll (0-99).
 * @return Der ursprüngliche Wert der Zahl.
 */
uint8_t varTo7Seg(uint8_t zahl)
{
    uint8_t einer = 0;   /**< Variable zur Speicherung der Einerstelle */
    uint8_t zehner = 0;  /**< Variable zur Speicherung der Zehnerstelle */
    int i = 0;           /**< Schleifenzähler für die Anzeigedauer */
    
    /** Fehlerbehandlung: Wenn Zahl > 99, wird 0 angezeigt (Reset-Verhalten) */
    if(zahl > 99)
    {
        set7Seg(0);
    }
    else
    {
        /** Berechnet die Einerstelle mittels Modulo-Operator */
        einer = zahl % 10;
        /** Berechnet die Zehnerstelle mittels Ganzzahldivision */
        zehner = zahl / 10;
    }
    
    /** Multiplexing-Schleife: Wiederholt das Umschalten ca. 51 Mal (~510ms Gesamtdauer) */
    for(i = 0; i < 51; i++)
    {
        /** Aktiviert die erste Stelle (Zehner) */
        segEnable(1);
        /** Gibt das Zehner-Muster aus */
        set7Seg(zehner);
        /** Kurze Pause, damit das Auge das Leuchten wahrnimmt */
        wait_ms(5);
        
        /** Aktiviert die zweite Stelle (Einer) */
        segEnable(2);
        /** Gibt das Einer-Muster aus */
        set7Seg(einer);
        /** Kurze Pause vor dem nächsten Wechsel */
        wait_ms(5);
    }
    
    return zahl; /** Gibt den übergebenen Wert zurück */
}
    
/**
 * @brief Hauptprogramm (Entry Point).
 * @return int Statuscode (wird bei Embedded-Systemen nie erreicht).
 */
int main(void)
{
    /** Initialisiert die GPIO-Konfiguration */
    portConfig();

    uint8_t zahl = 99;   /**< Startwert (hier nicht direkt genutzt) */
    uint16_t tick = 0;   /**< Unbenutzte Variable für Zeitstempel/Ticks */
    int i = 0;           /**< Schleifenzähler für die Zählschleife */
    
    /** Endlosschleife des Programms */
    while(1)
    {
        /** Zählt von 0 bis 99 hoch */
        for(i = 0; i < 100; i++)
        {
            /** Zeigt die aktuelle Zahl auf der 7-Segment-Anzeige an */
            varTo7Seg(i); 
        }
        
        /** Pausiert nach dem Zählvorgang für 2 Sekunden */
        wait_ms(2000);
    }
}