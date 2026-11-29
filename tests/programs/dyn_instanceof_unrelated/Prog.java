class Robot {
    String charge() {
        return "charged";
    }

    String name() {
        return "robot";
    }
}

class Parrot {
    String name() {
        return "parrot";
    }
}

public class Prog {
    public static void run() {
        Robot robot = new Robot();
        System.out.println(robot.name() + " " + robot.charge());
        System.out.println(new Parrot().name() + " fed");
    }
}
