static int e19Choose(const E19Features &f) {
    return (f.gpu_heterogeneity <= 1.1316652530392988 ? (f.B <= 3.5 ? 0 : (f.N <= 20.5 ? 0 : 1)) : (f.parallelism <= 37.016577540106951 ? (f.gpu_heterogeneity <= 12.209781209781209 ? (f.parallelism <= 13.482142857142858 ? 0 : 0) : 0) : 0));
}
