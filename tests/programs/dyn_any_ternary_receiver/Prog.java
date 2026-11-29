class Robot {
    int id;

    Robot(int id) {
        this.id = id;
    }

    String name() {
        return "robot-" + id;
    }
}

class Person {
    String first;

    Person(String first) {
        this.first = first;
    }

    String name() {
        return first;
    }
}

public class Prog {
    static String greet(boolean useRobot, int n) {
        Object who = useRobot ? (Object) new Robot(n) : new Person("ann");
        return "hello " + (who instanceof Robot ? ((Robot) who).name() : ((Person) who).name());
    }

    public static void run() {
        System.out.println(greet(true, 7));
        System.out.println(greet(false, 7));
        for (int i = 0; i < 3; i++) {
            System.out.println(greet(i % 2 == 0, i));
        }
    }
}
