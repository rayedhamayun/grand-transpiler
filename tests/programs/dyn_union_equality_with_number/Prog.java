class Point {
    int x;
    int y;

    Point(int x, int y) {
        this.x = x;
        this.y = y;
    }

    int sum() {
        return x + y;
    }
}

public class Prog {
    static String isThree(Object v) {
        return v.equals(3) ? "three" : "not three";
    }

    public static void run() {
        System.out.println(isThree(3));
        System.out.println(isThree(4));
        System.out.println(isThree(new Point(1, 2)));
        System.out.println(isThree("3"));
    }
}
