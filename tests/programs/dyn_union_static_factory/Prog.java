class Sq {
    int side;

    Sq(int side) {
        this.side = side;
    }

    int area() {
        return side * side;
    }

    String kind() {
        return "square";
    }
}

class Tri {
    int w;
    int height;

    Tri(int w, int height) {
        this.w = w;
        this.height = height;
    }

    int area() {
        return w * height / 2;
    }

    String kind() {
        return "triangle";
    }
}

class Shapes {
    static Object make(String kind, int n) {
        if (kind.equals("sq")) {
            return new Sq(n);
        }
        return new Tri(n, n * 2);
    }
}

public class Prog {
    static String describe(Object s) {
        if (s instanceof Sq) {
            return ((Sq) s).kind() + " " + ((Sq) s).area();
        }
        return ((Tri) s).kind() + " " + ((Tri) s).area();
    }

    static int area(Object s) {
        return s instanceof Sq ? ((Sq) s).area() : ((Tri) s).area();
    }

    public static void run() {
        Object a = Shapes.make("sq", 3);
        Object b = Shapes.make("tri", 4);
        System.out.println(describe(a));
        System.out.println(describe(b));
        System.out.println(area(Shapes.make("sq", 2)) + area(Shapes.make("tri", 2)));
    }
}
