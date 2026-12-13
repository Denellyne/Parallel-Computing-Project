So now we ask: how does our algorithm perform?

We benchmarked computation time of a given number of generations with different processor counts and input sizes yielding the tables that soon follow.

Personal machine - CPU: AMD Ryzen 5 7600X (12) @ 5.46 GHz; 16GB of
RAM; On Arch Linux x86 64.

Considering a problem with a number of rows $R$ and a number of columns $C$. We refer to the size of our problem/board/world as $n$, where $n = R \times C$.

Let the speedup for a given input and $p$ processors running be defined as: 

$S(p) = T(1)/T(p)$ where $T(p)$ is the computation time for a certain number of generations.

To more appropriatly gage the efficient use of processing power we define efficiency relative to the number of processors used: 

$E(p) =S(p)/p$

Looking at the computation times in table $T(p)$, we see that:
- For small boards (5x5, 10x10, 20x20) the overhead of parallelism becomes cumbersome. Speedup tending to 0 since the volume of work to be done is small enough, to would be better haddled by a single process.

- For larger boards (100x100, 200x200) we start to see some benefit to the ditributing the work as $T(p)$ decreases. However, looking at $E(p)$ as a definitive indicator on the return of the processors invested to this computation, we see that the speedup achieved is sublinear relative to the number of processes.

The above points would suggest that our implementation or the problem itself are not efficietly in a parallel system.

To evaluate the computation cost brought about by parallelisation we used the _Karp-Flatt $e$ metric_*  
$e = \frac{1/S(p) \space - \space 1/p}{1 - 1/p}$

Looking to TableXX we see how $e$ changes as $p$ increases.
The decrease in $e$ as $p$ increases would suggest that the overhead cost of parallelsim has significatly reduced efficiency.

*Slides "Performance Metrics" Parallel Computing 2026/2027 by Ricardo Rocha and Fernando Silva

e.i. Considering that the processing time of a given process:

$C(seq) + C(par)/p + C(com)$ 

The portion of time spent on parallelism related tasks $C(com)$ is large enought to negativly impact efficiency.

---

In an atempt to produce processor utilisation we implemented a load balancing algorithm that optimises the submatrix of the board a given process work on. The result on the efficiency table suggest that a balanced 100x100 board out preforms and unlalanced 100x100 board. Meaning that even with the cost of the added overhead, this optimisation had a possitive impact on computation time that was greater than its overhead. However, the inefficincies in the implementation as a whole may influence these results, and the difference in the efficiency. 

$T(p)$ for balanced vs unbalanced 100x100 boards yielded upwards of 20% faster times. Since this trend was not consistent for p=16 it would be wise to test with larger inputs and other machines. Even so, the results show that the load balancer suceeded in decreased the $T(p)$ for all $p$ tested.

---

So where else could we improve?

The board's state is updated in stages, first the rabbits than the foxes. With an algorithm that allowed the foxes to move before all rabbits have moved (while still respecting the rabbits close enough to be impacted by such a change) we could reduce the computation time for each generation. However this would go against the specifications of the problem.

It may also be important to consider that for a large enough board, memory swapping and cache misses could impact instruction execution time for certain memory dependant sections of the code. Thought the _Karp-Flatt $e$ metric_ had an increasing trend, it tended to decrease as the size of the board increased. For a large enough board, $e$ may show a new trend. Nevertheless, more work ought to be done on the present implementation considering the yielded efficiency $E(p)$ values.

```latex
% Please add the following required packages to your document preamble:
% \usepackage[table,xcdraw]{xcolor}
% Beamer presentation requires \usepackage{colortbl} instead of \usepackage[table,xcdraw]{xcolor}
\begin{table}[]
\centering
\definecolor{oddrow}{HTML}{FFFFFF}
\definecolor{evenrow}{HTML}{F6F8F9}
\rowcolors{29}{oddrow}{evenrow}
\begin{tabular}{|l|l|r|r|r|r|r|}
\hline
\rowcolor[HTML]{356854} 
{\color[HTML]{FFFFFF} Time}              & {\color[HTML]{FFFFFF} sep}                                                   & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 1}} & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 2}} & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 4}} & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 8}} & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 16}} \\ \hline
\rowcolor[HTML]{FFFFFF} 
{\color[HTML]{434343} 5x5}               & \multicolumn{1}{r|}{\cellcolor[HTML]{FFFFFF}{\color[HTML]{434343} 0.003}}    & {\color[HTML]{434343} 0.009}                                          & {\color[HTML]{434343} 0.026}                                          & {\color[HTML]{434343} 0.068}                                          & {\color[HTML]{434343} 0.139}                                          & {\color[HTML]{434343} 0.255}                                           \\ \hline
\rowcolor[HTML]{F6F8F9} 
{\color[HTML]{434343} 10x10}             & \multicolumn{1}{r|}{\cellcolor[HTML]{F6F8F9}{\color[HTML]{434343} 0.129}}    & {\color[HTML]{434343} 0.215}                                          & {\color[HTML]{434343} 0.335}                                          & {\color[HTML]{434343} 0.873}                                          & {\color[HTML]{434343} 2.347}                                          & {\color[HTML]{434343} 4.683}                                           \\ \hline
\rowcolor[HTML]{FFFFFF} 
{\color[HTML]{434343} 20x20}             & \multicolumn{1}{r|}{\cellcolor[HTML]{FFFFFF}{\color[HTML]{434343} 3.792}}    & {\color[HTML]{434343} 6.426}                                          & {\color[HTML]{434343} 6.799}                                          & {\color[HTML]{434343} 10.899}                                         & {\color[HTML]{434343} 26.002}                                         & {\color[HTML]{434343} 66.171}                                          \\ \hline
\rowcolor[HTML]{F6F8F9} 
{\color[HTML]{434343} 100x100}           & \multicolumn{1}{r|}{\cellcolor[HTML]{F6F8F9}{\color[HTML]{434343} 998.165}}  & {\color[HTML]{434343} 1407.233}                                       & {\color[HTML]{434343} 801.658}                                        & {\color[HTML]{434343} 555.657}                                        & {\color[HTML]{434343} 621.648}                                        & {\color[HTML]{434343} 1134.283}                                        \\ \hline
\rowcolor[HTML]{FFFFFF} 
{\color[HTML]{434343} 100x100\_unbal01}  & \multicolumn{1}{r|}{\cellcolor[HTML]{FFFFFF}{\color[HTML]{434343} 726.726}}  & {\color[HTML]{434343} 1079.946}                                       & {\color[HTML]{434343} 676.407}                                        & {\color[HTML]{434343} 563.789}                                        & {\color[HTML]{434343} 616.019}                                        & {\color[HTML]{434343} 1117.571}                                        \\ \hline
\rowcolor[HTML]{F6F8F9} 
{\color[HTML]{434343} 100x100\_unbal02}  & \multicolumn{1}{r|}{\cellcolor[HTML]{F6F8F9}{\color[HTML]{434343} 987.574}}  & {\color[HTML]{434343} 1396.538}                                       & {\color[HTML]{434343} 862.729}                                        & {\color[HTML]{434343} 701.045}                                        & {\color[HTML]{434343} 761.986}                                        & {\color[HTML]{434343} 1256.504}                                        \\ \hline
\rowcolor[HTML]{FFFFFF} 
{\color[HTML]{434343} 200x200}           & \multicolumn{1}{r|}{\cellcolor[HTML]{FFFFFF}{\color[HTML]{434343} 3773.975}} & {\color[HTML]{434343} 5490.091}                                       & {\color[HTML]{434343} 3022.963}                                       & {\color[HTML]{434343} 2078.844}                                       & {\color[HTML]{434343} 1514.891}                                       & {\color[HTML]{434343} 1600.896}                                        \\ \hline
                                         &                                                                              & \multicolumn{1}{l|}{}                                                 & \multicolumn{1}{l|}{}                                                 & \multicolumn{1}{l|}{}                                                 & \multicolumn{1}{l|}{}                                                 & \multicolumn{1}{l|}{}                                                  \\ \hline
\rowcolor[HTML]{356854} 
{\color[HTML]{FFFFFF} SpeedUp}           & {\color[HTML]{FFFFFF} sep}                                                   & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 1}} & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 2}} & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 4}} & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 8}} & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 16}} \\ \hline
\rowcolor[HTML]{FFFFFF} 
{\color[HTML]{434343} 5x5}               &                                                                              & {\color[HTML]{434343} 1}                                              & {\color[HTML]{434343} 0.3462}                                         & {\color[HTML]{434343} 0.1324}                                         & {\color[HTML]{434343} 0.0647}                                         & {\color[HTML]{434343} 0.0353}                                          \\ \hline
\rowcolor[HTML]{F6F8F9} 
{\color[HTML]{434343} 10x10}             &                                                                              & {\color[HTML]{434343} 1}                                              & {\color[HTML]{434343} 0.6418}                                         & {\color[HTML]{434343} 0.2463}                                         & {\color[HTML]{434343} 0.0916}                                         & {\color[HTML]{434343} 0.0459}                                          \\ \hline
\rowcolor[HTML]{FFFFFF} 
{\color[HTML]{434343} 20x20}             &                                                                              & {\color[HTML]{434343} 1}                                              & {\color[HTML]{434343} 0.9451}                                         & {\color[HTML]{434343} 0.5896}                                         & {\color[HTML]{434343} 0.2471}                                         & {\color[HTML]{434343} 0.0971}                                          \\ \hline
\rowcolor[HTML]{F6F8F9} 
{\color[HTML]{434343} 100x100}           &                                                                              & {\color[HTML]{434343} 1}                                              & {\color[HTML]{434343} 1.7554}                                         & {\color[HTML]{434343} 2.5326}                                         & {\color[HTML]{434343} 2.2637}                                         & {\color[HTML]{434343} 1.2406}                                          \\ \hline
\rowcolor[HTML]{FFFFFF} 
{\color[HTML]{434343} 100x100\_unbal01}  &                                                                              & {\color[HTML]{434343} 1}                                              & {\color[HTML]{434343} 1.5966}                                         & {\color[HTML]{434343} 1.9155}                                         & {\color[HTML]{434343} 1.7531}                                         & {\color[HTML]{434343} 0.9663}                                          \\ \hline
\rowcolor[HTML]{F6F8F9} 
{\color[HTML]{434343} 100x100\_unbal02}  &                                                                              & {\color[HTML]{434343} 1}                                              & {\color[HTML]{434343} 1.6187}                                         & {\color[HTML]{434343} 1.9921}                                         & {\color[HTML]{434343} 1.8328}                                         & {\color[HTML]{434343} 1.1114}                                          \\ \hline
\rowcolor[HTML]{FFFFFF} 
{\color[HTML]{434343} 200x200}           &                                                                              & {\color[HTML]{434343} 1}                                              & {\color[HTML]{434343} 1.8161}                                         & {\color[HTML]{434343} 2.6409}                                         & {\color[HTML]{434343} 3.6241}                                         & {\color[HTML]{434343} 3.4294}                                          \\ \hline
                                         &                                                                              & \multicolumn{1}{l|}{}                                                 & \multicolumn{1}{l|}{}                                                 & \multicolumn{1}{l|}{}                                                 & \multicolumn{1}{l|}{}                                                 & \multicolumn{1}{l|}{}                                                  \\ \hline
\rowcolor[HTML]{356854} 
{\color[HTML]{FFFFFF} Efficiency}        & {\color[HTML]{FFFFFF} sep}                                                   & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 1}} & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 2}} & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 4}} & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 8}} & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 16}} \\ \hline
\rowcolor[HTML]{FFFFFF} 
{\color[HTML]{434343} 5x5}               & {\color[HTML]{434343} -}                                                     & {\color[HTML]{434343} 1}                                              & {\color[HTML]{434343} 0.1731}                                         & {\color[HTML]{434343} 0.0331}                                         & {\color[HTML]{434343} 0.0081}                                         & {\color[HTML]{434343} 0.0022}                                          \\ \hline
\rowcolor[HTML]{F6F8F9} 
{\color[HTML]{434343} 10x10}             & {\color[HTML]{434343} -}                                                     & {\color[HTML]{434343} 1}                                              & {\color[HTML]{434343} 0.3209}                                         & {\color[HTML]{434343} 0.0616}                                         & {\color[HTML]{434343} 0.0115}                                         & {\color[HTML]{434343} 0.0029}                                          \\ \hline
\rowcolor[HTML]{FFFFFF} 
{\color[HTML]{434343} 20x20}             & {\color[HTML]{434343} -}                                                     & {\color[HTML]{434343} 1}                                              & {\color[HTML]{434343} 0.4726}                                         & {\color[HTML]{434343} 0.1474}                                         & {\color[HTML]{434343} 0.0309}                                         & {\color[HTML]{434343} 0.0061}                                          \\ \hline
\rowcolor[HTML]{F6F8F9} 
{\color[HTML]{434343} 100x100}           & {\color[HTML]{434343} -}                                                     & {\color[HTML]{434343} 1}                                              & {\color[HTML]{434343} 0.8777}                                         & {\color[HTML]{434343} 0.6332}                                         & {\color[HTML]{434343} 0.283}                                          & {\color[HTML]{434343} 0.0775}                                          \\ \hline
\rowcolor[HTML]{FFFFFF} 
{\color[HTML]{434343} 100x100\_unbal01}  & {\color[HTML]{434343} -}                                                     & {\color[HTML]{434343} 1}                                              & {\color[HTML]{434343} 0.7983}                                         & {\color[HTML]{434343} 0.4789}                                         & {\color[HTML]{434343} 0.2191}                                         & {\color[HTML]{434343} 0.0604}                                          \\ \hline
\rowcolor[HTML]{F6F8F9} 
{\color[HTML]{434343} 100x100\_unbal02}  & {\color[HTML]{434343} -}                                                     & {\color[HTML]{434343} 1}                                              & {\color[HTML]{434343} 0.8094}                                         & {\color[HTML]{434343} 0.498}                                          & {\color[HTML]{434343} 0.2291}                                         & {\color[HTML]{434343} 0.0695}                                          \\ \hline
\rowcolor[HTML]{FFFFFF} 
{\color[HTML]{434343} 200x200}           & {\color[HTML]{434343} -}                                                     & {\color[HTML]{434343} 1}                                              & {\color[HTML]{434343} 0.9081}                                         & {\color[HTML]{434343} 0.6602}                                         & {\color[HTML]{434343} 0.453}                                          & {\color[HTML]{434343} 0.2143}                                          \\ \hline
                                         &                                                                              & \multicolumn{1}{l|}{}                                                 & \multicolumn{1}{l|}{}                                                 & \multicolumn{1}{l|}{}                                                 & \multicolumn{1}{l|}{}                                                 & \multicolumn{1}{l|}{}                                                  \\ \hline
\rowcolor[HTML]{356854} 
{\color[HTML]{FFFFFF} Karp-Flatt MEtric} & {\color[HTML]{FFFFFF} e}                                                     & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 1}} & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 2}} & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 4}} & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 8}} & \multicolumn{1}{l|}{\cellcolor[HTML]{356854}{\color[HTML]{FFFFFF} 16}} \\ \hline
{\color[HTML]{434343} 5x5}               &                                                                              & \multicolumn{1}{l|}{\cellcolor[HTML]{FFFFFF}}                         & {\color[HTML]{434343} 4.777}                                          & {\color[HTML]{434343} 9.7372}                                         & {\color[HTML]{434343} 17.5211}                                        & {\color[HTML]{434343} 30.1505}                                         \\ \hline
{\color[HTML]{434343} 10x10}             &                                                                              & \multicolumn{1}{l|}{\cellcolor[HTML]{F6F8F9}}                         & {\color[HTML]{434343} 2.1162}                                         & {\color[HTML]{434343} 5.0801}                                         & {\color[HTML]{434343} 12.3337}                                        & {\color[HTML]{434343} 23.1723}                                         \\ \hline
{\color[HTML]{434343} 20x20}             &                                                                              & \multicolumn{1}{l|}{\cellcolor[HTML]{FFFFFF}}                         & {\color[HTML]{434343} 1.1162}                                         & {\color[HTML]{434343} 1.9281}                                         & {\color[HTML]{434343} 4.4822}                                         & {\color[HTML]{434343} 10.9186}                                         \\ \hline
{\color[HTML]{434343} 100x100}           &                                                                              & \multicolumn{1}{l|}{\cellcolor[HTML]{F6F8F9}}                         & {\color[HTML]{434343} 0.1393}                                         & {\color[HTML]{434343} 0.1931}                                         & {\color[HTML]{434343} 0.362}                                          & {\color[HTML]{434343} 0.7931}                                          \\ \hline
{\color[HTML]{434343} 100x100\_unbal01}  &                                                                              & \multicolumn{1}{l|}{\cellcolor[HTML]{FFFFFF}}                         & {\color[HTML]{434343} 0.2527}                                         & {\color[HTML]{434343} 0.3627}                                         & {\color[HTML]{434343} 0.509}                                          & {\color[HTML]{434343} 1.0372}                                          \\ \hline
{\color[HTML]{434343} 100x100\_unbal02}  &                                                                              & \multicolumn{1}{l|}{\cellcolor[HTML]{F6F8F9}}                         & {\color[HTML]{434343} 0.2356}                                         & {\color[HTML]{434343} 0.336}                                          & {\color[HTML]{434343} 0.4807}                                         & {\color[HTML]{434343} 0.8931}                                          \\ \hline
{\color[HTML]{434343} 200x200}           &                                                                              & \multicolumn{1}{l|}{\cellcolor[HTML]{FFFFFF}}                         & {\color[HTML]{434343} 0.1013}                                         & {\color[HTML]{434343} 0.1715}                                         & {\color[HTML]{434343} 0.1725}                                         & {\color[HTML]{434343} 0.2444}                                          \\ \hline
\end{tabular}
\end{table}
```