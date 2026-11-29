class Robot {
    int power = 3;

    String name() {
        return "robot";
    }

    void greet(String who) {
        System.out.println("beep " + who);
    }
}

class Parrot {
    int power = 1;

    String name() {
        return "parrot";
    }

    void greet(String who) {
        System.out.println("hello " + who);
    }
}

public class Prog {
    public static void run() {
        Robot robot = new Robot();
        robot.greet("cy");
        System.out.println(robot.power * 10);
        Parrot parrot = new Parrot();
        parrot.greet("di");
        System.out.println(parrot.power * 10);
    }
}
