package frc.robot;

import edu.wpi.first.wpilibj.TimedRobot;
import edu.wpi.first.wpilibj.Timer;
import frc.robot.OperatorGlasses.*;

public class Robot extends TimedRobot {
    // Ensure port matches the Arduino's slot in the Driver Station USB tab
    private final OperatorGlasses m_glasses = new OperatorGlasses(1);
    private int m_testCounter = 0;
    private double m_nextStepTime = 0;

 @Override
public void simulationPeriodic() {
    double now = edu.wpi.first.wpilibj.Timer.getFPGATimestamp();

    if (now >= m_nextStepTime) {
        m_nextStepTime = now + 1.0; // Change every second

        // The counter (0-15) represents all 4 bits:
        // Bit 3: Flash | Bits 0-2: Color
        
        // Apply counter to LED 0
        boolean flash0 = (m_testCounter & 0x08) != 0;
        int colorIdx0 = m_testCounter & 0x07;
        m_glasses.setLED(
            OperatorGlasses.LedNumber.k0, 
            OperatorGlasses.Color.values()[colorIdx0], 
            flash0
        );

        // Apply same counter to LED 1 for verification
        m_glasses.setLED(
            OperatorGlasses.LedNumber.k1, 
            OperatorGlasses.Color.values()[colorIdx0], 
            flash0
        );

        // Apply same counter to LED 2 for verification
        m_glasses.setLED(
            OperatorGlasses.LedNumber.k2, 
            OperatorGlasses.Color.values()[colorIdx0], 
            flash0
        );        

        // Apply same counter to LED 2 for verification
        m_glasses.setLED(
            OperatorGlasses.LedNumber.k3, 
            OperatorGlasses.Color.values()[colorIdx0], 
            flash0
        );   

        System.out.printf(">>> Testing Hex: 0x%1X (Color: %d, Flash: %b)\n", 
            m_testCounter, colorIdx0, flash0);

        m_glasses.flush();

        // Increment and wrap at 16
        m_testCounter = (m_testCounter + 1) % 16;
    }
}
}