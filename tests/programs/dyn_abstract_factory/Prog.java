abstract class Shape {
    abstract int area();

    String report() {
        return "area " + area();
    }
}

class Rect extends Shape {
    int w;
    int h;

    Rect(int w, int h) {
        this.w = w;
        this.h = h;
    }

    @Override
    int area() {
        return w * h;
    }
}

class Dot extends Shape {
    Dot() {
    }

    @Override
    int area() {
        return 0;
    }
}

public class Prog {
    static Object create(String kind) {
        if (kind.equals("rect")) {
            return new Rect(3, 4);
        }
        return new Dot();
    }

    public static void run() {
        Object a = create("rect");
        Object b = create("dot");
        System.out.println(((Shape) a).report());
        System.out.println(((Shape) b).report());
        System.out.println(((Shape) a).area() + ((Shape) b).area());
    }
}
