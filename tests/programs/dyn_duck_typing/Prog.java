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
        System.out.println(robot.name() + " " + robot.power);
        robot.greet("ann");
        Parrot parrot = new Parrot();
        System.out.println(parrot.name() + " " + parrot.power);
        parrot.greet("bob");
    }
}
